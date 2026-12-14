/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file indexing.c
 * @brief SQL functions for indexing: points, cells and cell boundaries.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

/** The cell containing a point, as INTEGER or as TEXT. */
static void tmplLatLngToCell(sqlite3_context *context, sqlite3_value **argv,
                             IndexForm form) {
  double lat, lng;
  int res;
  if (!argDouble(context, argv[0], &lat) ||
      !argDouble(context, argv[1], &lng) || !argInt(context, argv[2], &res)) {
    return;
  }
  LatLng ll = {.lat = degsToRads(lat), .lng = degsToRads(lng)};
  H3Index out;
  H3Error err = latLngToCell(&ll, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexAs(context, form, out);
}

void sql_latLngToCell(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 3);
  tmplLatLngToCell(context, argv, INDEX_AS_INTEGER);
}

void sql_latLngToCellString(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 3);
  tmplLatLngToCell(context, argv, INDEX_AS_TEXT);
}

void sql_cellToLat(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, cellToLatLng, COORDINATE_LAT);
}

void sql_cellToLng(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, cellToLatLng, COORDINATE_LNG);
}

void sql_cellToLatLngWkt(sqlite3_context *context, int argc,
                         sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToPoint(context, argv, cellToLatLng, FORMAT_WKT);
}

void sql_cellToLatLngGeoJson(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToPoint(context, argv, cellToLatLng, FORMAT_GEOJSON);
}

void sql_cellToLatLngWkb(sqlite3_context *context, int argc,
                         sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToPoint(context, argv, cellToLatLng, FORMAT_WKB);
}

void sql_cellToLatLngSpatialite(sqlite3_context *context, int argc,
                                sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToPoint(context, argv, cellToLatLng, FORMAT_SPATIALITE);
}

void sql_cellToLatLngGpkg(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToPoint(context, argv, cellToLatLng, FORMAT_GEOPACKAGE);
}

void sql_cellToBoundaryWkt(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                      FORMAT_WKT);
}

void sql_cellToBoundaryGeoJson(sqlite3_context *context, int argc,
                               sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                      FORMAT_GEOJSON);
}

void sql_cellToBoundaryWkb(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                      FORMAT_WKB);
}

void sql_cellToBoundarySpatialite(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                      FORMAT_SPATIALITE);
}

void sql_cellToBoundaryGpkg(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                      FORMAT_GEOPACKAGE);
}
