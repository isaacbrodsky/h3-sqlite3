/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file vertexes.c
 * @brief SQL functions for vertexes.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>

void sql_cellToVertex(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 2);
  tmplIndexIntToIndex(context, argc, argv, cellToVertex, 0);
}

void sql_vertexToLat(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, vertexToLatLng, COORDINATE_LAT);
}

void sql_vertexToLng(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, vertexToLatLng, COORDINATE_LNG);
}

void sql_isValidVertex(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexIsValid(context, argv, isValidVertex);
}

/*
 * Functions that give several rows
 */

void table_cellToVertexes(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndexes(result, argv, 6, cellToVertexes);
}

/** edgeToVertexes with the vertexes as an array. */
static H3Error edgeToVertexArray(H3Index edge, H3Index *out) {
  return edgeToVertexes(edge, &out[0], &out[1]);
}

void table_edgeToVertexes(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndexes(result, argv, 2, edgeToVertexArray);
}
