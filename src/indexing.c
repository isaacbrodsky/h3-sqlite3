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

void sql_latLngToCell(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 3);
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
  resultIndex(context, out);
}

void sql_cellToLat(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, radsToDegs(ll.lat));
}

void sql_cellToLng(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  LatLng ll;
  H3Error err = cellToLatLng(index, &ll);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, radsToDegs(ll.lng));
}
