/**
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
                             int asText) {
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
  if (asText) {
    resultIndexText(context, out);
  } else {
    resultIndex(context, out);
  }
}

void sql_latLngToCell(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 3);
  tmplLatLngToCell(context, argv, 0);
}

void sql_latLngToCellString(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 3);
  tmplLatLngToCell(context, argv, 1);
}

void sql_cellToLat(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, cellToLatLng, 0);
}

void sql_cellToLng(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  tmplIndexToLatOrLng(context, argv, cellToLatLng, 1);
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
