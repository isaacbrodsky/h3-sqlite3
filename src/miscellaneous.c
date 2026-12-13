/**
 * h3-sqlite3
 * Copyright 2022 Isaac Brodsky
 */

/** @file miscellaneous.c
 * @brief SQL functions for cell counts and angle conversion.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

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
