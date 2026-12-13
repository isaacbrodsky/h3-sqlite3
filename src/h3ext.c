/**
 * h3-sqlite3
 * Copyright 2022 Isaac Brodsky
 */

#include "h3ext.h"
#include "sqlite3ext.h"
SQLITE_EXTENSION_INIT1
#include <assert.h>
#include <h3/h3api.h>

/**
 * Returns nonzero if any argument is SQL NULL. Functions in this extension
 * return NULL when given a NULL argument, which is what SQLite does when a
 * function returns without setting a result.
 */
static int anyNull(int argc, sqlite3_value **argv) {
  for (int i = 0; i < argc; i++) {
    if (sqlite3_value_type(argv[i]) == SQLITE_NULL) {
      return 1;
    }
  }
  return 0;
}

/** Fail the SQL function call with the H3 library's description of `err`. */
static void resultH3Error(sqlite3_context *context, H3Error err) {
  sqlite3_result_error(context, describeH3Error(err), -1);
}

static void sql_latLngToCell(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 3);
  if (anyNull(argc, argv)) {
    return;
  }
  // Latitude and longitude are in degrees. Set to 0 if not a double
  double lat = sqlite3_value_double(argv[0]);
  double lng = sqlite3_value_double(argv[1]);
  LatLng ll = {.lat = degsToRads(lat), .lng = degsToRads(lng)};
  int res = sqlite3_value_int(argv[2]);
  H3Index out;
  H3Error err = latLngToCell(&ll, res, &out);
  if (err == E_SUCCESS) {
    sqlite3_result_int64(context, out);
  } else {
    resultH3Error(context, err);
  }
}

static void sql_cellToLat(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err == E_SUCCESS) {
    sqlite3_result_double(context, radsToDegs(ll.lat));
  } else {
    resultH3Error(context, err);
  }
}

static void sql_cellToLng(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err == E_SUCCESS) {
    sqlite3_result_double(context, radsToDegs(ll.lng));
  } else {
    resultH3Error(context, err);
  }
}

static void sql_cellToParent(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2 || argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  int res;
  H3Index index = sqlite3_value_int64(argv[0]);
  if (argc == 1) {
    res = getResolution(index) - 1;
  } else {
    res = sqlite3_value_int(argv[1]);
  }
  H3Index parent;
  H3Error err = cellToParent(index, res, &parent);
  if (err == E_SUCCESS) {
    sqlite3_result_int64(context, parent);
  } else {
    resultH3Error(context, err);
  }
}

static void sql_getResolution(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  int res = getResolution(index);
  sqlite3_result_int(context, res);
}

static void sql_getBaseCellNumber(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  int res = getBaseCellNumber(index);
  sqlite3_result_int(context, res);
}

static void sql_isValidCell(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  int res = isValidCell(index);
  sqlite3_result_int(context, res);
}

static void sql_stringToH3(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  // Return type is unsigned
  const char *indexStr = (const char *)sqlite3_value_text(argv[0]);
  H3Index out;
  H3Error err = stringToH3(indexStr, &out);
  if (err == E_SUCCESS) {
    sqlite3_result_int64(context, out);
  } else {
    resultH3Error(context, err);
  }
}

static void sql_h3ToString(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  char out[17] = {0};
  H3Error err = h3ToString(index, out, sizeof(out));
  if (err == E_SUCCESS) {
    sqlite3_result_text(context, out, -1, SQLITE_TRANSIENT);
  } else {
    resultH3Error(context, err);
  }
}

static void sql_isResClassIII(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  int res = isResClassIII(index);
  sqlite3_result_int(context, res);
}

static void sql_isPentagon(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  if (anyNull(argc, argv)) {
    return;
  }
  H3Index index = sqlite3_value_int64(argv[0]);
  int res = isPentagon(index);
  sqlite3_result_int(context, res);
}

#ifdef _WIN32
__declspec(dllexport)
#endif
    int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                          const sqlite3_api_routines *pApi) {
  int rc = SQLITE_OK;
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg; /* Unused parameter */
  rc = sqlite3_create_function(db, "h3_latlng_to_cell", 3,
                               SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                   SQLITE_DETERMINISTIC,
                               0, sql_latLngToCell, 0, 0);
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_cell_to_lat", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_cellToLat, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_cell_to_lng", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_cellToLng, 0, 0);
  }
  if (rc == SQLITE_OK) {
    // Infer resolution
    rc = sqlite3_create_function(db, "h3_cell_to_parent", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_cellToParent, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_cell_to_parent", 2,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_cellToParent, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_get_resolution", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_getResolution, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_get_base_cell_number", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_getBaseCellNumber, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_string_to_h3", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_stringToH3, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_h3_to_string", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_h3ToString, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_is_valid_cell", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_isValidCell, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_is_res_class_iii", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_isResClassIII, 0, 0);
  }
  if (rc == SQLITE_OK) {
    rc = sqlite3_create_function(db, "h3_is_pentagon", 1,
                                 SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                     SQLITE_DETERMINISTIC,
                                 0, sql_isPentagon, 0, 0);
  }
  return rc;
}
