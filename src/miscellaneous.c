/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file miscellaneous.c
 * @brief SQL functions for cell counts, angle conversion and the H3 version.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>
#include <stdbool.h>

void sql_getNumCells(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  int res;
  if (!argInt(context, argv[0], &res)) {
    return;
  }
  int64_t out;
  H3Error err = getNumCells(res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

void sql_res0CellCount(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv;
  sqlite3_result_int(context, res0CellCount());
}

void sql_pentagonCount(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv;
  sqlite3_result_int(context, pentagonCount());
}

void sql_degsToRads(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  double degrees;
  if (!argDouble(context, argv[0], &degrees)) {
    return;
  }
  sqlite3_result_double(context, degsToRads(degrees));
}

void sql_radsToDegs(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  double radians;
  if (!argDouble(context, argv[0], &radians)) {
    return;
  }
  sqlite3_result_double(context, radsToDegs(radians));
}

/** Turns a macro's value into a string literal. */
#define H3EXT_STR(x) #x
/** Expands a macro and turns its value into a string literal. */
#define H3EXT_XSTR(x) H3EXT_STR(x)

/** The version of H3 that the extension was built with, such as "4.6.0". */
#define H3EXT_H3_VERSION                                                       \
  H3EXT_XSTR(H3_VERSION_MAJOR)                                                 \
  "." H3EXT_XSTR(H3_VERSION_MINOR) "." H3EXT_XSTR(H3_VERSION_PATCH)

void sql_h3Version(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv;
  sqlite3_result_text(context, H3EXT_H3_VERSION, -1, SQLITE_STATIC);
}

/*
 * Functions that give several rows
 */

void table_getRes0Cells(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv; /* Unused parameter */
  H3Index *out = tableAllocate(result, res0CellCount());
  if (!out) {
    return;
  }
  H3Error err = getRes0Cells(out);
  // getRes0Cells has no arguments that could be wrong
  if (err) {                   // LCOV_EXCL_BR_LINE
    assert(false);             // LCOV_EXCL_LINE
    tableH3Error(result, err); // LCOV_EXCL_LINE
  }
}

void table_getPentagons(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  int res;
  if (!tableArgInt(result, argv[0], &res)) {
    return;
  }
  H3Index *out = tableAllocate(result, pentagonCount());
  if (!out) {
    return;
  }
  H3Error err = getPentagons(res, out);
  if (err) {
    tableH3Error(result, err);
  }
}
