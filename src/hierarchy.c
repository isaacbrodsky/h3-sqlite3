/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file hierarchy.c
 * @brief SQL functions for the cell hierarchy: parents and children.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>
#include <stdbool.h>

/** With one argument, the parent resolution is one coarser than the cell. */
void sql_cellToParent(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  tmplIndexIntToIndex(context, argc, argv, cellToParent, -1);
}

/** With one argument, the child resolution is one finer than the cell. */
void sql_cellToCenterChild(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  tmplIndexIntToIndex(context, argc, argv, cellToCenterChild, 1);
}

/** With one argument, the child resolution is one finer than the cell. */
void sql_cellToChildrenSize(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  H3Index index;
  int res;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  if (argc == 1) {
    res = getResolution(index) + 1;
  } else if (!argInt(context, argv[1], &res)) {
    return;
  }
  int64_t out;
  H3Error err = cellToChildrenSize(index, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

void sql_cellToChildPos(sqlite3_context *context, int argc,
                        sqlite3_value **argv) {
  assert(argc == 2);
  H3Index child;
  int parentRes;
  if (!argIndex(context, argv[0], &child) ||
      !argInt(context, argv[1], &parentRes)) {
    return;
  }
  int64_t out;
  H3Error err = cellToChildPos(child, parentRes, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

void sql_childPosToCell(sqlite3_context *context, int argc,
                        sqlite3_value **argv) {
  assert(argc == 3);
  sqlite3_int64 childPos;
  H3Index parent;
  int childRes;
  if (!argInt64(context, argv[0], &childPos) ||
      !argIndex(context, argv[1], &parent) ||
      !argInt(context, argv[2], &childRes)) {
    return;
  }
  H3Index out;
  H3Error err = childPosToCell(childPos, parent, childRes, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[1], out);
}

/*
 * Functions that give several rows
 */

void table_cellToChildren(TableResult *result, int argc, sqlite3_value **argv) {
  H3Index parent;
  int res;
  if (!tableArgIndex(result, argv[0], &parent)) {
    return;
  }
  if (argc == 1) {
    res = getResolution(parent) + 1;
  } else if (!tableArgInt(result, argv[1], &res)) {
    return;
  }
  int64_t size;
  H3Error err = cellToChildrenSize(parent, res, &size);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  H3Index *out = tableAllocate(result, size);
  if (!out) {
    return;
  }
  err = cellToChildren(parent, res, out);
  // The size was found for the same arguments
  if (err) {                   // LCOV_EXCL_BR_LINE
    assert(false);             // LCOV_EXCL_LINE
    tableH3Error(result, err); // LCOV_EXCL_LINE
  }
}

void table_compactCells(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index *cells;
  sqlite3_int64 count;
  if (!tableArgIndexArray(result, argv[0], &cells, &count)) {
    return;
  }
  // The compacted set has at most as many cells
  H3Index *out = tableAllocate(result, count);
  if (out) {
    H3Error err = compactCells(cells, out, count);
    if (err) {
      tableH3Error(result, err);
    }
  }
  sqlite3_free(cells);
}

void table_uncompactCells(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  H3Index *cells;
  sqlite3_int64 count;
  int res;
  // The resolution is read first, as there is nothing to free if it is NULL
  if (!tableArgInt(result, argv[1], &res) ||
      !tableArgIndexArray(result, argv[0], &cells, &count)) {
    return;
  }
  int64_t size;
  H3Error err = uncompactCellsSize(cells, count, res, &size);
  if (!err) {
    H3Index *out = tableAllocate(result, size);
    if (out) {
      err = uncompactCells(cells, count, out, size, res);
    }
  }
  if (err) {
    tableH3Error(result, err);
  }
  sqlite3_free(cells);
}
