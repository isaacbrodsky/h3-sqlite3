/**
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file vertexes.c
 * @brief SQL functions for vertexes.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

void sql_cellToVertex(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 2);
  tmplIndexIntToIndex(context, argc, argv, cellToVertex, 0);
}

void sql_vertexToLat(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, vertexToLatLng, 0);
}

void sql_vertexToLng(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, vertexToLatLng, 1);
}

void sql_isValidVertex(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexIsValid(context, argv, isValidVertex);
}
