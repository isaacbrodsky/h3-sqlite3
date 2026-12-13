/**
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file measurement.c
 * @brief SQL functions for measurement: areas, lengths and distances.
 */

#include "common.h"
#include "functions.h"
#include <assert.h>

/** h3_cell_area(cell, unit), where unit is 'km2', 'm2' or 'rads2'. */
void sql_cellArea(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT])(H3Index, double *) = {
      [UNIT_KM] = cellAreaKm2,
      [UNIT_M] = cellAreaM2,
      [UNIT_RADS] = cellAreaRads2,
  };
  tmplIndexToMeasure(context, argv, &AREA_UNITS, &functions);
}

/** h3_edge_length(edge, unit), where unit is 'km', 'm' or 'rads'. */
void sql_edgeLength(sqlite3_context *context, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT])(H3Index, double *) = {
      [UNIT_KM] = edgeLengthKm,
      [UNIT_M] = edgeLengthM,
      [UNIT_RADS] = edgeLengthRads,
  };
  tmplIndexToMeasure(context, argv, &LENGTH_UNITS, &functions);
}

/** h3_get_hexagon_area_avg(res, unit), where unit is 'km2' or 'm2'. */
void sql_getHexagonAreaAvg(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT_NO_RADS])(int, double *) = {
      [UNIT_KM] = getHexagonAreaAvgKm2,
      [UNIT_M] = getHexagonAreaAvgM2,
  };
  tmplResToMeasure(context, argv, &AREA_UNITS_NO_RADS, &functions);
}

/** h3_get_hexagon_edge_length_avg(res, unit), where unit is 'km' or 'm'. */
void sql_getHexagonEdgeLengthAvg(sqlite3_context *context, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT_NO_RADS])(int, double *) = {
      [UNIT_KM] = getHexagonEdgeLengthAvgKm,
      [UNIT_M] = getHexagonEdgeLengthAvgM,
  };
  tmplResToMeasure(context, argv, &LENGTH_UNITS_NO_RADS, &functions);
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
