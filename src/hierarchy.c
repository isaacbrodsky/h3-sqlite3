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
  indexIntToIndex(context, argc, argv, cellToParent, -1);
}
