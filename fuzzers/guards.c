/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file guards.c
 * @brief Inputs that the fuzzers skip, because H3 is too slow on them.
 *
 * Each guard is for a problem in H3 that the extension does not work around.
 * Inputs that hit one time out, which would hide the problems the fuzzers are
 * for, so the fuzzers skip them until H3 is fixed.
 */

#include "guards.h"

#include <h3/h3api.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/*
 * TODO: Remove this guard once H3 is fixed.
 *
 * When H3 cannot find a grid disk or ring the fast way, such as near a
 * pentagon, it falls back to an algorithm that is very slow: about 11 seconds
 * for a grid disk with k = 400, and about 10 times as long each time k
 * doubles. That is a problem in H3 that the extension does not work around,
 * and inputs that hit it time out, so the fuzzers for the functions that take
 * k skip inputs whose k is larger than this.
 */
#define GUARD_MAX_K 100

int isKGuarded(const char *name) {
  return strcmp(name, "h3_grid_disk") == 0 ||
         strcmp(name, "h3_grid_disk_distances") == 0 ||
         strcmp(name, "h3_grid_ring") == 0;
}

/*
 * TODO: Remove this guard once H3 is fixed.
 *
 * H3's polygonToCells traces each edge of a polygon one cell at a time, so it
 * takes time in proportion to the length of the edges in cells, however few
 * cells are in the polygon. A thin polygon with long edges at a fine
 * resolution has a small size estimate, so the heap limit does not stop it:
 * one at resolution 12, with edges tens of degrees long, takes 6.5 seconds,
 * and each finer resolution is about 2.6 times as slow. That is a problem in
 * H3 that the extension does not work around, and inputs that hit it time
 * out, so the fuzzers for the functions that call polygonToCells skip inputs
 * whose polygon has edges longer in all than this many cells. The
 * experimental functions call another algorithm, and are not guarded.
 */
#define GUARD_MAX_EDGE_CELLS 100000

int isPolygonGuarded(const char *name) {
  return strcmp(name, "h3_polygon_wkt_to_cells") == 0 ||
         strcmp(name, "h3_polygon_wkt_to_cells_string") == 0 ||
         strcmp(name, "h3_polygon_geojson_to_cells") == 0 ||
         strcmp(name, "h3_polygon_geojson_to_cells_string") == 0;
}

/**
 * Whether the argument that `reader` is at, as bindArgument would bind it, is
 * a number larger than GUARD_MAX_K. Text that holds a number counts as that
 * number, as the functions accept it.
 */
int isLargeK(sqlite3 *db, Reader reader) {
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(db, "SELECT abs(?1) > ?2", -1, &statement, 0) !=
      SQLITE_OK) {
    return 1;
  }
  sqlite3_bind_int(statement, 2, GUARD_MAX_K);
  // abs() fails for the smallest integer, which is large too
  int large = bindArgument(statement, 1, &reader) != SQLITE_OK ||
              sqlite3_step(statement) != SQLITE_ROW ||
              sqlite3_column_int(statement, 0);
  sqlite3_finalize(statement);
  return large;
}

/**
 * Whether the polygon and resolution arguments that `reader` is at, as
 * bindArgument would bind them, are a polygon whose edges are longer in all
 * than GUARD_MAX_EDGE_CELLS cells at that resolution. Each pair of numbers in
 * the text is taken to be a point, whatever the text is, so this counts the
 * edges between rings and of text that is not a polygon too, which only makes
 * it skip more.
 */
int isLongPolygon(sqlite3 *db, Reader reader) {
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(db, "SELECT ?1, ?2", -1, &statement, 0) != SQLITE_OK) {
    return 1;
  }
  int isLong = 0;
  if (bindArgument(statement, 1, &reader) != SQLITE_OK ||
      bindArgument(statement, 2, &reader) != SQLITE_OK ||
      sqlite3_step(statement) != SQLITE_ROW) {
    isLong = 1;
  } else if (sqlite3_column_type(statement, 0) == SQLITE_TEXT &&
             sqlite3_value_numeric_type(sqlite3_column_value(statement, 1)) ==
                 SQLITE_INTEGER) {
    // The functions read text as a number, and a resolution that is not
    // valid fails before the polygon is traced
    sqlite3_int64 res = sqlite3_column_int64(statement, 1);
    double edgeKm;
    if (res >= INT32_MIN && res <= INT32_MAX &&
        getHexagonEdgeLengthAvgKm((int)res, &edgeKm) == E_SUCCESS) {
      const char *text = (const char *)sqlite3_column_text(statement, 0);
      double edgeRads = edgeKm / 6371.007180918475; // Earth's radius in km
      double cells = 0;
      double values[2];
      int count = 0;
      LatLng last = {0, 0};
      int points = 0;
      static const char *numberStart = "0123456789+-.";
      while (text && *text) {
        char *end = (char *)text;
        double value = 0;
        if (strchr(numberStart, *text)) {
          value = strtod(text, &end);
        }
        if (end == text) {
          text++;
          continue;
        }
        text = end;
        values[count++] = value;
        if (count == 2) {
          // Longitude first, in degrees
          LatLng point = {degsToRads(values[1]), degsToRads(values[0])};
          if (points++) {
            cells += greatCircleDistanceRads(&last, &point) / edgeRads;
          }
          last = point;
          count = 0;
        }
      }
      // H3 closes a ring that is left open, with an edge no longer than the
      // rest of the ring, so twice the points' path bounds what is traced.
      // Not a number, such as for a coordinate of 1e999, counts as long.
      isLong = !(2 * cells <= GUARD_MAX_EDGE_CELLS);
    }
  }
  sqlite3_finalize(statement);
  return isLong;
}
