/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file directedEdges.c
 * @brief SQL functions for directed edges.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>

void sql_cellsToDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &destination)) {
    return;
  }
  H3Index out;
  H3Error err = cellsToDirectedEdge(origin, destination, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[0], out);
}

void sql_isValidDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexIsValid(context, argv, isValidDirectedEdge);
}

void sql_getDirectedEdgeOrigin(sqlite3_context *context, int argc,
                               sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndex(context, argv, getDirectedEdgeOrigin);
}

void sql_getDirectedEdgeDestination(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndex(context, argv, getDirectedEdgeDestination);
}

void sql_reverseDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndex(context, argv, reverseDirectedEdge);
}

void sql_directedEdgeToBoundaryWkt(sqlite3_context *context, int argc,
                                   sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, directedEdgeToBoundary,
                      GEOMETRY_LINESTRING, FORMAT_WKT);
}

void sql_directedEdgeToBoundaryGeoJson(sqlite3_context *context, int argc,
                                       sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, directedEdgeToBoundary,
                      GEOMETRY_LINESTRING, FORMAT_GEOJSON);
}

void sql_directedEdgeToBoundaryWkb(sqlite3_context *context, int argc,
                                   sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, directedEdgeToBoundary,
                      GEOMETRY_LINESTRING, FORMAT_WKB);
}

void sql_directedEdgeToBoundarySpatialite(sqlite3_context *context, int argc,
                                          sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, directedEdgeToBoundary,
                      GEOMETRY_LINESTRING, FORMAT_SPATIALITE);
}

void sql_directedEdgeToBoundaryGpkg(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, directedEdgeToBoundary,
                      GEOMETRY_LINESTRING, FORMAT_GEOPACKAGE);
}

/*
 * Functions that give several rows
 */

void table_originToDirectedEdges(TableResult *result, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndexes(result, argv, 6, originToDirectedEdges);
}

void table_directedEdgeToCells(TableResult *result, int argc,
                               sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToIndexes(result, argv, 2, directedEdgeToCells);
}
