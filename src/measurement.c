/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file measurement.c
 * @brief SQL functions for measurement: areas, lengths and distances.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

/** h3_cell_area(cell, unit), where unit is 'km^2', 'm^2' or 'rads^2'. */
void sql_cellArea(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  tmplIndexToMeasure(context, argv, &AREA_UNITS, cellAreaKm2, cellAreaM2,
                     cellAreaRads2);
}

/** h3_edge_length(edge, unit), where unit is 'km', 'm' or 'rads'. */
void sql_edgeLength(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  tmplIndexToMeasure(context, argv, &LENGTH_UNITS, edgeLengthKm, edgeLengthM,
                     edgeLengthRads);
}

/** h3_get_hexagon_area_avg(res, unit), where unit is 'km^2' or 'm^2'. */
void sql_getHexagonAreaAvg(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 2);
  tmplResToMeasure(context, argv, &AREA_UNITS_NO_RADS, getHexagonAreaAvgKm2,
                   getHexagonAreaAvgM2);
}

/** h3_get_hexagon_edge_length_avg(res, unit), where unit is 'km' or 'm'. */
void sql_getHexagonEdgeLengthAvg(sqlite3_context *context, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 2);
  tmplResToMeasure(context, argv, &LENGTH_UNITS_NO_RADS,
                   getHexagonEdgeLengthAvgKm, getHexagonEdgeLengthAvgM);
}

/**
 * h3_great_circle_distance(lat1, lng1, lat2, lng2, unit), where the
 * coordinates are in degrees and unit is 'km', 'm' or 'rads'.
 */
void sql_greatCircleDistance(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 5);
  double coords[4];
  Unit unit;
  for (int i = 0; i < 4; i++) {
    if (!argDouble(context, argv[i], &coords[i])) {
      return;
    }
  }
  if (!argUnit(context, argv[4], &LENGTH_UNITS, &unit)) {
    return;
  }
  LatLng a = {.lat = degsToRads(coords[0]), .lng = degsToRads(coords[1])};
  LatLng b = {.lat = degsToRads(coords[2]), .lng = degsToRads(coords[3])};
  double out;
  if (unit == UNIT_KM) {
    out = greatCircleDistanceKm(&a, &b);
  } else if (unit == UNIT_M) {
    out = greatCircleDistanceM(&a, &b);
  } else {
    out = greatCircleDistanceRads(&a, &b);
  }
  sqlite3_result_double(context, out);
}
