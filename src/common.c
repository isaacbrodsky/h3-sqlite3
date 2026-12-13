/**
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file common.c
 * @brief Reading arguments and setting results, shared by the SQL functions.
 */

#include "common.h"
#include <limits.h>
#include <string.h>

/** Fail the SQL function call with `message`, prefixed by its SQL name. */
void resultError(sqlite3_context *context, const char *message) {
  const char *name = (const char *)sqlite3_user_data(context);
  /* Function names and messages are short, so this does not truncate. */
  char full[256];
  sqlite3_snprintf(sizeof(full), full, "%s: %s", name, message);
  sqlite3_result_error(context, full, -1);
}

/** Fail the SQL function call with the H3 library's description of `err`. */
void resultH3Error(sqlite3_context *context, H3Error err) {
  resultError(context, describeH3Error(err));
}

/** Set the result of the SQL function call to an H3 index. */
void resultIndex(sqlite3_context *context, H3Index index) {
  sqlite3_result_int64(context, (sqlite3_int64)index);
}

/**
 * Parse the text form of an H3 index: 1 to 16 hexadecimal digits and nothing
 * else. This is stricter than stringToH3, which stops at the first character
 * it does not understand and so accepts trailing garbage.
 *
 * @return 1 on success, 0 if the text is not an index.
 */
int parseIndexText(const unsigned char *text, int length, H3Index *out) {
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
IndexStatus indexFromValue(sqlite3_value *value, H3Index *out) {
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
int argIndex(sqlite3_context *context, sqlite3_value *value, H3Index *out) {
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
int argInt(sqlite3_context *context, sqlite3_value *value, int *out) {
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
int argDouble(sqlite3_context *context, sqlite3_value *value, double *out) {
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
