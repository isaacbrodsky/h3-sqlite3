/**
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file inspection.c
 * @brief SQL functions for inspecting, constructing and validating indexes.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

void sql_getResolution(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, getResolution(index));
}

void sql_getBaseCellNumber(sqlite3_context *context, int argc,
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
void sql_isValidCell(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  IndexStatus status = indexFromValue(argv[0], &index);
  if (status == INDEX_NULL) {
    return;
  }
  sqlite3_result_int(context, status == INDEX_OK && isValidCell(index));
}

/** Also accepts an INTEGER, which is returned unchanged. */
void sql_stringToH3(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndex(context, index);
}

/** Also accepts TEXT, which is returned in lower case. */
void sql_h3ToString(sqlite3_context *context, int argc, sqlite3_value **argv) {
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

void sql_isResClassIII(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, isResClassIII(index));
}

void sql_isPentagon(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, isPentagon(index));
}
