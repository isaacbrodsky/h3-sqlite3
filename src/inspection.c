/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file inspection.c
 * @brief SQL functions for inspecting, constructing and validating indexes.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>
#include <stdbool.h>

void sql_getResolution(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToInt(context, argv, getResolution);
}

void sql_getBaseCellNumber(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToInt(context, argv, getBaseCellNumber);
}

void sql_getIndexDigit(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 2);
  H3Index index;
  int res;
  if (!argIndex(context, argv[0], &index) || !argInt(context, argv[1], &res)) {
    return;
  }
  int out;
  H3Error err = getIndexDigit(index, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, out);
}

/**
 * h3_construct_cell(res, baseCellNumber, digit1, ..., digitRes). Takes one
 * digit argument for each resolution from 1 to res.
 */
static void tmplConstructCell(sqlite3_context *context, int argc,
                              sqlite3_value **argv, IndexForm form) {
  int res, baseCellNumber;
  int digits[H3EXT_MAX_RES] = {0};
  if (argc < 2) {
    resultError(context, "expected a resolution, a base cell number and one "
                         "digit for each resolution");
    return;
  }
  if (!argInt(context, argv[0], &res) ||
      !argInt(context, argv[1], &baseCellNumber)) {
    return;
  }
  if (res < 0 || res > H3EXT_MAX_RES) {
    resultH3Error(context, E_RES_DOMAIN);
    return;
  }
  if (argc != 2 + res) {
    resultError(context, "expected one digit for each resolution");
    return;
  }
  for (int i = 0; i < res; i++) {
    if (!argInt(context, argv[2 + i], &digits[i])) {
      return;
    }
  }
  H3Index out;
  H3Error err = constructCell(res, baseCellNumber, digits, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexAs(context, form, out);
}

void sql_constructCell(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  tmplConstructCell(context, argc, argv, INDEX_AS_INTEGER);
}

void sql_constructCellString(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  tmplConstructCell(context, argc, argv, INDEX_AS_TEXT);
}

/** Always returns INTEGER. Also accepts an INTEGER, returned unchanged. */
void sql_stringToH3(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndex(context, index);
}

/** Always returns TEXT. Also accepts TEXT, returned in lower case. */
void sql_h3ToString(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndexText(context, index);
}

void sql_isValidCell(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexIsValid(context, argv, isValidCell);
}

void sql_isValidIndex(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexIsValid(context, argv, isValidIndex);
}

void sql_isResClassIII(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToInt(context, argv, isResClassIII);
}

void sql_isPentagon(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToInt(context, argv, isPentagon);
}

void sql_maxFaceCount(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  int out;
  /* maxFaceCount returns success for every index. */
  H3Error err = maxFaceCount(index, &out);
  if (err) {                     // LCOV_EXCL_BR_LINE
    assert(false);               // LCOV_EXCL_LINE
    resultH3Error(context, err); // LCOV_EXCL_LINE
    return;                      // LCOV_EXCL_LINE
  }
  sqlite3_result_int(context, out);
}

/*
 * Functions that give several rows
 */

void table_getIcosahedronFaces(TableResult *result, int argc,
                               sqlite3_value **argv) {
  assert(argc == 1);
  H3Index cell;
  if (!tableArgIndex(result, argv[0], &cell)) {
    return;
  }
  // A cell is on at most 5 faces
  int faces[5];
  int count;
  H3Error err = maxFaceCount(cell, &count);
  /* maxFaceCount returns success for every index. */
  if (err) {                   // LCOV_EXCL_BR_LINE
    assert(false);             // LCOV_EXCL_LINE
    tableH3Error(result, err); // LCOV_EXCL_LINE
    return;                    // LCOV_EXCL_LINE
  }
  assert(count <= 5);
  err = getIcosahedronFaces(cell, faces);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  H3Index *out = tableAllocate(result, count);
  if (!out) {
    return;
  }
  for (int i = 0; i < count; i++) {
    // An unused entry is -1, which the table leaves out
    out[i] = (H3Index)(sqlite3_int64)faces[i];
  }
}
