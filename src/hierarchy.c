/**
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file hierarchy.c
 * @brief SQL functions for the cell hierarchy: parents and children.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

/** With one argument, the parent resolution is one coarser than the cell. */
void sql_cellToParent(sqlite3_context *context, int argc,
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
