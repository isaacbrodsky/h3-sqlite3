/**
 * h3-sqlite3
 * Copyright 2022 Isaac Brodsky
 */

#include "h3ext.h"
#include "sqlite3ext.h"
SQLITE_EXTENSION_INIT1
#include <assert.h>
#include <h3/h3api.h>
#include <limits.h>

/*
 * Conventions shared by every SQL function in this extension:
 *
 * - A NULL argument gives a NULL result. SQLite returns NULL when a function
 *   returns without setting a result, so the arg* helpers below report a NULL
 *   argument by returning 0 without setting anything.
 * - H3 indexes are accepted as INTEGER or as hexadecimal TEXT, and are always
 *   returned as INTEGER.
 * - Latitude and longitude are in degrees.
 * - Errors are reported as "<sql function name>: <message>". The name comes
 *   from the user data pointer given at registration.
 */

/** Result of reading an H3 index from an SQL value. */
typedef enum {
  INDEX_OK,       /**< The value held an index */
  INDEX_NULL,     /**< The value was NULL */
  INDEX_BAD_TEXT, /**< The value was TEXT but not 1 to 16 hex digits */
  INDEX_BAD_TYPE  /**< The value was a REAL or a BLOB */
} IndexStatus;

/** Fail the SQL function call with `message`, prefixed by its SQL name. */
static void resultError(sqlite3_context *context, const char *message) {
  const char *name = (const char *)sqlite3_user_data(context);
  /* Function names and messages are short, so this does not truncate. */
  char full[256];
  sqlite3_snprintf(sizeof(full), full, "%s: %s", name, message);
  sqlite3_result_error(context, full, -1);
}

/** Fail the SQL function call with the H3 library's description of `err`. */
static void resultH3Error(sqlite3_context *context, H3Error err) {
  resultError(context, describeH3Error(err));
}

/** Set the result of the SQL function call to an H3 index. */
static void resultIndex(sqlite3_context *context, H3Index index) {
  sqlite3_result_int64(context, (sqlite3_int64)index);
}

/**
 * Parse the text form of an H3 index: 1 to 16 hexadecimal digits and nothing
 * else. This is stricter than stringToH3, which stops at the first character
 * it does not understand and so accepts trailing garbage.
 *
 * @return 1 on success, 0 if the text is not an index.
 */
static int parseIndexText(const unsigned char *text, int length, H3Index *out) {
  /*
   * SQLite gives no text when it runs out of memory converting the value to
   * UTF-8, which the tests cannot make happen.
   */
  if (text == 0) { // LCOV_EXCL_BR_LINE
    return 0;      // LCOV_EXCL_LINE
  }
  if (length < 1 || length > 16) {
    return 0;
  }
  H3Index index = 0;
  for (int i = 0; i < length; i++) {
    unsigned char c = text[i];
    unsigned int digit;
    if (c >= '0' && c <= '9') {
      digit = c - '0';
    } else if (c >= 'a' && c <= 'f') {
      digit = c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
      digit = c - 'A' + 10;
    } else {
      return 0;
    }
    index = (index << 4) | digit;
  }
  *out = index;
  return 1;
}

/** Read an H3 index from an SQL value without reporting errors. */
static IndexStatus indexFromValue(sqlite3_value *value, H3Index *out) {
  switch (sqlite3_value_type(value)) {
  case SQLITE_NULL:
    return INDEX_NULL;
  case SQLITE_INTEGER:
    *out = (H3Index)sqlite3_value_int64(value);
    return INDEX_OK;
  case SQLITE_TEXT: {
    const unsigned char *text = sqlite3_value_text(value);
    int length = sqlite3_value_bytes(value);
    return parseIndexText(text, length, out) ? INDEX_OK : INDEX_BAD_TEXT;
  }
  default:
    return INDEX_BAD_TYPE;
  }
}

/**
 * Read an H3 index argument.
 *
 * @return 1 if `out` was set. 0 if the function should return now, because
 * the argument was NULL or because an error has been reported.
 */
static int argIndex(sqlite3_context *context, sqlite3_value *value,
                    H3Index *out) {
  switch (indexFromValue(value, out)) {
  case INDEX_OK:
    return 1;
  case INDEX_NULL:
    return 0;
  case INDEX_BAD_TEXT:
    resultError(context, "H3 index text must be 1 to 16 hexadecimal digits");
    return 0;
  default:
    resultError(context, "H3 index must be an INTEGER or hexadecimal TEXT");
    return 0;
  }
}

/**
 * Read an integer argument, such as a resolution. Text that holds an integer
 * is accepted. Fractional numbers are not.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argInt(sqlite3_context *context, sqlite3_value *value, int *out) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return 0;
  case SQLITE_INTEGER: {
    sqlite3_int64 v = sqlite3_value_int64(value);
    if (v < INT_MIN || v > INT_MAX) {
      resultError(context, "integer argument is out of range");
      return 0;
    }
    *out = (int)v;
    return 1;
  }
  default:
    resultError(context, "expected an integer argument");
    return 0;
  }
}

/**
 * Read a floating point argument, such as a latitude. Integers and text that
 * holds a number are accepted.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argDouble(sqlite3_context *context, sqlite3_value *value,
                     double *out) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return 0;
  case SQLITE_INTEGER:
  case SQLITE_FLOAT:
    *out = sqlite3_value_double(value);
    return 1;
  default:
    resultError(context, "expected a numeric argument");
    return 0;
  }
}

static void sql_latLngToCell(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 3);
  double lat, lng;
  int res;
  if (!argDouble(context, argv[0], &lat) ||
      !argDouble(context, argv[1], &lng) || !argInt(context, argv[2], &res)) {
    return;
  }
  LatLng ll = {.lat = degsToRads(lat), .lng = degsToRads(lng)};
  H3Index out;
  H3Error err = latLngToCell(&ll, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndex(context, out);
}

static void sql_cellToLat(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, radsToDegs(ll.lat));
}

static void sql_cellToLng(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, radsToDegs(ll.lng));
}

/** With one argument, the parent resolution is one coarser than the cell. */
static void sql_cellToParent(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  H3Index index;
  int res;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  if (argc == 1) {
    res = getResolution(index) - 1;
  } else if (!argInt(context, argv[1], &res)) {
    return;
  }
  H3Index parent;
  H3Error err = cellToParent(index, res, &parent);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndex(context, parent);
}

static void sql_getResolution(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, getResolution(index));
}

static void sql_getBaseCellNumber(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, getBaseCellNumber(index));
}

/**
 * Unlike the other functions, a value that cannot be read as an index is
 * reported as not valid rather than as an error.
 */
static void sql_isValidCell(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  IndexStatus status = indexFromValue(argv[0], &index);
  if (status == INDEX_NULL) {
    return;
  }
  sqlite3_result_int(context, status == INDEX_OK && isValidCell(index));
}

/** Also accepts an INTEGER, which is returned unchanged. */
static void sql_stringToH3(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndex(context, index);
}

/** Also accepts TEXT, which is returned in lower case. */
static void sql_h3ToString(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  char out[17] = {0};
  /* h3ToString fails only when the buffer is too small, and this one is not. */
  H3Error err = h3ToString(index, out, sizeof(out));
  assert(!err);
  (void)err;
  sqlite3_result_text(context, out, -1, SQLITE_TRANSIENT);
}

static void sql_isResClassIII(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, isResClassIII(index));
}

static void sql_isPentagon(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, isPentagon(index));
}

/** An SQL function provided by this extension. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  int argc;         /**< Number of arguments */
  void (*function)(sqlite3_context *, int, sqlite3_value **);
} H3ExtFunction;

/**
 * Every SQL function in the extension. A name appears more than once when the
 * function accepts different numbers of arguments.
 */
static const H3ExtFunction h3extFunctions[] = {
    {"h3_latlng_to_cell", 3, sql_latLngToCell},
    {"h3_cell_to_lat", 1, sql_cellToLat},
    {"h3_cell_to_lng", 1, sql_cellToLng},
    {"h3_cell_to_parent", 1, sql_cellToParent},
    {"h3_cell_to_parent", 2, sql_cellToParent},
    {"h3_get_resolution", 1, sql_getResolution},
    {"h3_get_base_cell_number", 1, sql_getBaseCellNumber},
    {"h3_string_to_h3", 1, sql_stringToH3},
    {"h3_h3_to_string", 1, sql_h3ToString},
    {"h3_is_valid_cell", 1, sql_isValidCell},
    {"h3_is_res_class_iii", 1, sql_isResClassIII},
    {"h3_is_pentagon", 1, sql_isPentagon},
};

#ifdef _WIN32
__declspec(dllexport)
#endif
    int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                          const sqlite3_api_routines *pApi) {
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg; /* Unused parameter */
  int count = sizeof(h3extFunctions) / sizeof(h3extFunctions[0]);
  for (int i = 0; i < count; i++) {
    const H3ExtFunction *f = &h3extFunctions[i];
    int rc = sqlite3_create_function(db, f->name, f->argc,
                                     SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                         SQLITE_DETERMINISTIC,
                                     (void *)f->name, f->function, 0, 0);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  return SQLITE_OK;
}
