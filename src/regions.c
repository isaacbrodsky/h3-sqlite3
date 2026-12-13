/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file regions.c
 * @brief SQL functions for regions: the cells in a polygon, and the polygons
 * that outline cells.
 */

#include "functions.h"
#include "tables.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

/** The message for an argument that is not a polygon in `format`. */
static const char *notAPolygon(GeometryFormat format) {
  return format == FORMAT_GEOJSON ? "expected a GeoJSON Polygon"
                                  : "expected a WKT POLYGON";
}

/** The error for a polygon that there is not enough memory to read. */
static const char noMemory[] = "not enough memory for the polygon";

/** A point of a polygon as it is read, with the number of its ring. */
typedef struct {
  LatLng vertex;
  sqlite3_int64 ring;
} RingVertex;

/**
 * Rewrite a WKT polygon as the coordinates of a GeoJSON one, so that SQLite
 * can read both: `POLYGON((0 1,2 3,4 5))` becomes `[[[0,1],[2,3],[4,5]]]`.
 * This only checks what it needs to. Reading the result as JSON finds the
 * other mistakes, such as brackets that do not match.
 *
 * @return The coordinates, to free with sqlite3_free. 0 if the text is not a
 * WKT polygon, or if there is not enough memory, in which case `outOfMemory`
 * is set to 1.
 */
static char *wktToCoordinates(sqlite3 *db, const char *wkt, int *outOfMemory) {
  static const char *spaces = " \t\r\n";
  wkt += strspn(wkt, spaces);
  if (sqlite3_strnicmp(wkt, "POLYGON", 7) != 0) {
    return 0;
  }
  wkt += 7;
  sqlite3_str *out = sqlite3_str_new(db);
  int inPoint = 0; // Between the first number of a point and its end
  int spaced = 0;  // There was a space since the last number of the point
  for (; *wkt; wkt++) {
    char c = *wkt;
    if (strchr(spaces, c)) {
      spaced = inPoint;
    } else if (c == '(' || c == ')' || c == ',') {
      if (inPoint) {
        sqlite3_str_appendchar(out, 1, ']');
        inPoint = 0;
      }
      sqlite3_str_appendchar(out, 1, c == '(' ? '[' : c == ')' ? ']' : ',');
    } else if (strchr("0123456789+-.eE", c)) {
      if (!inPoint) {
        sqlite3_str_appendchar(out, 1, '[');
        inPoint = 1;
      } else if (spaced) {
        sqlite3_str_appendchar(out, 1, ',');
      }
      spaced = 0;
      sqlite3_str_appendchar(out, 1, c);
    } else {
      // Not part of a polygon
      sqlite3_free(sqlite3_str_finish(out));
      return 0;
    }
  }
  *outOfMemory = sqlite3_str_errcode(out) == SQLITE_NOMEM;
  return sqlite3_str_finish(out);
}

/**
 * Read the points of a polygon with SQLite's JSON functions. `sql` is a
 * statement that gives a row of (ring, longitude, latitude) for each point of
 * the JSON text it is given. `notAPolygon` is the error for text that is not
 * one.
 *
 * @return An error message, or 0 if `out` was set to `count` points, which the
 * caller frees with sqlite3_free.
 */
static const char *readRingVertexes(sqlite3 *db, const char *sql,
                                    const char *json, const char *notAPolygon,
                                    RingVertex **out, sqlite3_int64 *count) {
  sqlite3_stmt *statement;
  int rc = sqlite3_prepare_v2(db, sql, -1, &statement, 0);
  RingVertex *vertexes = 0;
  sqlite3_int64 used = 0, capacity = 0;
  const char *error = 0;
  if (rc != SQLITE_OK) {
    // Unless an allocation failed, which is checked for after the rows
    error = "the SQLite JSON functions are not available";
  } else {
    sqlite3_bind_text(statement, 1, json, -1, SQLITE_STATIC);
  }
  while (!error && (rc = sqlite3_step(statement)) == SQLITE_ROW) {
    if (used == capacity) {
      capacity = capacity ? capacity * 2 : 64;
      RingVertex *grown = sqlite3_realloc64(vertexes, (sqlite3_uint64)capacity *
                                                          sizeof(RingVertex));
      if (!grown) {
        error = noMemory;
        break;
      }
      vertexes = grown;
    }
    // A coordinate that is not a number is NULL or text here
    int lngType = sqlite3_column_type(statement, 1);
    int latType = sqlite3_column_type(statement, 2);
    if ((lngType != SQLITE_INTEGER && lngType != SQLITE_FLOAT) ||
        (latType != SQLITE_INTEGER && latType != SQLITE_FLOAT)) {
      error = notAPolygon;
      break;
    }
    RingVertex *vertex = &vertexes[used++];
    vertex->ring = sqlite3_column_int64(statement, 0);
    vertex->vertex.lng = degsToRads(sqlite3_column_double(statement, 1));
    vertex->vertex.lat = degsToRads(sqlite3_column_double(statement, 2));
  }
  if (rc == SQLITE_NOMEM) {
    // An allocation failed in preparing the statement or in running it
    error = noMemory;
  } else if (!error && rc != SQLITE_DONE) {
    // The statement fails if the text is not JSON
    error = notAPolygon;
  }
  sqlite3_finalize(statement);
  if (error) {
    sqlite3_free(vertexes);
    return error;
  }
  *out = vertexes;
  *count = used;
  return 0;
}

/** Free what tableArgPolygon allocated for a polygon. */
static void freePolygon(GeoPolygon *polygon) {
  // The rings share one allocation, which the outer ring starts
  sqlite3_free(polygon->geoloop.verts);
  sqlite3_free(polygon->holes);
}

/**
 * Read a polygon argument, which is the text of a WKT `POLYGON` or of a
 * GeoJSON `Polygon` as `format` says, with coordinates in degrees and
 * longitude first. The first ring is the outline, and the other rings are
 * holes. A ring may repeat its first point at its end, as both formats ask
 * for, or leave it out.
 *
 * @return 1 if `out` was set, to free with freePolygon.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `result`.
 */
static int tableArgPolygon(TableResult *result, sqlite3_value *value,
                           GeometryFormat format, GeoPolygon *out) {
  static const char *wktSql =
      "SELECT ring.key, json_extract(point.value, '$[0]'), "
      "json_extract(point.value, '$[1]') "
      "FROM json_each(?1) AS ring CROSS JOIN json_each(ring.value) AS point";
  static const char *geoJsonSql =
      "SELECT ring.key, json_extract(point.value, '$[0]'), "
      "json_extract(point.value, '$[1]') "
      "FROM json_each(?1, '$.coordinates') AS ring "
      "CROSS JOIN json_each(ring.value) AS point "
      "WHERE json_extract(?1, '$.type') = 'Polygon'";
  const char *notPolygon = notAPolygon(format);
  if (sqlite3_value_type(value) == SQLITE_NULL) {
    return 0;
  }
  if (sqlite3_value_type(value) != SQLITE_TEXT) {
    tableError(result, notPolygon);
    return 0;
  }
  const char *text = (const char *)sqlite3_value_text(value);
  if (!text) {
    // SQLite could not allocate a copy of text that is not stored as UTF-8
    tableError(result, noMemory);
    return 0;
  }
  // Read the points, in the order of the text
  RingVertex *vertexes = 0;
  sqlite3_int64 count = 0;
  const char *error;
  if (format == FORMAT_GEOJSON) {
    error = readRingVertexes(result->db, geoJsonSql, text, notPolygon,
                             &vertexes, &count);
  } else {
    int wktNoMemory = 0;
    char *coordinates = wktToCoordinates(result->db, text, &wktNoMemory);
    error = coordinates   ? readRingVertexes(result->db, wktSql, coordinates,
                                             notPolygon, &vertexes, &count)
            : wktNoMemory ? noMemory
                          : notPolygon;
    sqlite3_free(coordinates);
  }
  if (error) {
    tableError(result, error);
    return 0;
  }
  // Move them to a polygon. Each hole is a ring after the first.
  sqlite3_int64 holes = 0;
  for (sqlite3_int64 i = 1; i < count; i++) {
    holes += vertexes[i].ring != vertexes[i - 1].ring;
  }
  LatLng *verts =
      sqlite3_malloc64((sqlite3_uint64)(count + 1) * sizeof(LatLng));
  GeoLoop *loops =
      sqlite3_malloc64((sqlite3_uint64)(holes + 1) * sizeof(GeoLoop));
  if (!verts || !loops) {
    error = noMemory;
  }
  GeoLoop *loop = loops;
  for (sqlite3_int64 i = 0; i < count && !error; i++) {
    if (i == 0 || vertexes[i].ring != vertexes[i - 1].ring) {
      loop = i == 0 ? loops : loop + 1;
      loop->verts = &verts[i];
      loop->numVerts = 0;
    }
    verts[i] = vertexes[i].vertex;
    loop->numVerts++;
    if (i + 1 == count || vertexes[i + 1].ring != vertexes[i].ring) {
      // The end of a ring. H3 closes rings itself.
      LatLng *first = &loop->verts[0], *last = &verts[i];
      if (first->lat == last->lat && first->lng == last->lng) {
        loop->numVerts--;
      }
      if (loop->numVerts < 3) {
        error = notPolygon;
      }
    }
  }
  sqlite3_free(vertexes);
  if (count == 0 && !error) {
    error = notPolygon;
  }
  if (error) {
    sqlite3_free(verts);
    sqlite3_free(loops);
    tableError(result, error);
    return 0;
  }
  // The holes are kept in an allocation of their own
  out->geoloop = loops[0];
  out->numHoles = (int)holes;
  out->holes = 0;
  if (holes > 0) {
    for (sqlite3_int64 i = 0; i < holes; i++) {
      loops[i] = loops[i + 1];
    }
    out->holes = loops;
  } else {
    sqlite3_free(loops);
  }
  return 1;
}

/** Read the argument that says which cells are in a polygon. */
static int tableArgContainment(TableResult *result, sqlite3_value *value,
                               uint32_t *out) {
  static const char *const names[] = {"center", "full", "overlapping",
                                      "overlapping_bbox"};
  if (sqlite3_value_type(value) == SQLITE_NULL) {
    return 0;
  }
  const char *text = (const char *)sqlite3_value_text(value);
  if (!text) {
    // SQLite could not allocate a copy of text that is not stored as UTF-8
    tableError(result, "not enough memory for the containment");
    return 0;
  }
  for (uint32_t mode = 0; mode < CONTAINMENT_INVALID; mode++) {
    if (strcmp(text, names[mode]) == 0) {
      *out = mode;
      return 1;
    }
  }
  tableError(result, "containment must be 'center', 'full', 'overlapping' or "
                     "'overlapping_bbox'");
  return 0;
}

/** f(polygon, res) giving the cells whose center is in the polygon. */
static void tmplPolygonToCells(TableResult *result, sqlite3_value **argv,
                               GeometryFormat format) {
  int res;
  GeoPolygon polygon;
  // The polygon is read last, as there is nothing to free without it
  if (!tableArgInt(result, argv[1], &res) ||
      !tableArgPolygon(result, argv[0], format, &polygon)) {
    return;
  }
  int64_t size;
  H3Error err = maxPolygonToCellsSize(&polygon, res, 0, &size);
  if (!err) {
    H3Index *out = tableAllocate(result, size);
    if (out) {
      err = polygonToCells(&polygon, res, 0, out);
    }
  }
  if (err) {
    tableH3Error(result, err);
  }
  freePolygon(&polygon);
}

/** f(polygon, res [, containment]) giving the cells in the polygon. */
static void tmplPolygonToCellsExperimental(TableResult *result, int argc,
                                           sqlite3_value **argv,
                                           GeometryFormat format) {
  int res;
  uint32_t flags = CONTAINMENT_CENTER;
  GeoPolygon polygon;
  if (!tableArgInt(result, argv[1], &res) ||
      (argc == 3 && !tableArgContainment(result, argv[2], &flags)) ||
      !tableArgPolygon(result, argv[0], format, &polygon)) {
    return;
  }
  int64_t size;
  H3Error err = maxPolygonToCellsSizeExperimental(&polygon, res, flags, &size);
  if (!err) {
    H3Index *out = tableAllocate(result, size);
    if (out) {
      err = polygonToCellsExperimental(&polygon, res, flags, size, out);
    }
  }
  if (err) {
    tableH3Error(result, err);
  }
  freePolygon(&polygon);
}

void table_polygonWktToCells(TableResult *result, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  tmplPolygonToCells(result, argv, FORMAT_WKT);
}

void table_polygonGeoJsonToCells(TableResult *result, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 2);
  tmplPolygonToCells(result, argv, FORMAT_GEOJSON);
}

void table_polygonWktToCellsExperimental(TableResult *result, int argc,
                                         sqlite3_value **argv) {
  tmplPolygonToCellsExperimental(result, argc, argv, FORMAT_WKT);
}

void table_polygonGeoJsonToCellsExperimental(TableResult *result, int argc,
                                             sqlite3_value **argv) {
  tmplPolygonToCellsExperimental(result, argc, argv, FORMAT_GEOJSON);
}

/*
 * Aggregate functions that give the outline of the cells they are given
 */

/** The cells an aggregate function has been given so far. */
typedef struct {
  H3Index *cells;
  sqlite3_int64 used;     /**< Number of cells */
  sqlite3_int64 capacity; /**< Number of cells there is room for */
} CellSet;

void agg_cellsToMultiPolygonStep(sqlite3_context *context, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 1);
  H3Index cell;
  // Like other aggregate functions, leave out NULL
  if (!argIndex(context, argv[0], &cell)) {
    return;
  }
  // SQLite keeps this for the group, and sets it to zero at first
  CellSet *set = sqlite3_aggregate_context(context, sizeof(CellSet));
  if (set && set->used == set->capacity) {
    sqlite3_int64 capacity = set->capacity ? set->capacity * 2 : 64;
    H3Index *grown = sqlite3_realloc64(set->cells, (sqlite3_uint64)capacity *
                                                       sizeof(H3Index));
    if (grown) {
      set->cells = grown;
      set->capacity = capacity;
    } else {
      set = 0;
    }
  }
  if (!set) {
    sqlite3_result_error_nomem(context);
    return;
  }
  set->cells[set->used++] = cell;
}

/** Add a point to the text of a geometry. */
static void appendPoint(sqlite3_str *str, GeometryFormat format, int first,
                        const LatLng *point) {
  // `!` keeps a decimal point on whole numbers, such as 0.0
  sqlite3_str_appendf(
      str, format == FORMAT_GEOJSON ? "%s[%!.15g,%!.15g]" : "%s%!.15g %!.15g",
      first ? "" : ",", radsToDegs(point->lng), radsToDegs(point->lat));
}

/**
 * Set the result of the SQL function call to polygons, as a WKT
 * `MULTIPOLYGON` or a GeoJSON `MultiPolygon`. Coordinates are in degrees,
 * longitude first, and each ring is closed by repeating its first point.
 */
static void resultMultiPolygon(sqlite3_context *context,
                               const LinkedGeoPolygon *polygons,
                               GeometryFormat format) {
  int json = format == FORMAT_GEOJSON;
  const char *open = json ? "[" : "(";
  const char *close = json ? "]" : ")";
  sqlite3_str *str = sqlite3_str_new(sqlite3_context_db_handle(context));
  sqlite3_str_appendall(str,
                        json ? "{\"type\":\"MultiPolygon\",\"coordinates\":["
                             : "MULTIPOLYGON(");
  for (const LinkedGeoPolygon *polygon = polygons; polygon;
       polygon = polygon->next) {
    sqlite3_str_appendf(str, "%s%s", polygon == polygons ? "" : ",", open);
    for (const LinkedGeoLoop *loop = polygon->first; loop; loop = loop->next) {
      sqlite3_str_appendf(str, "%s%s", loop == polygon->first ? "" : ",", open);
      for (const LinkedLatLng *point = loop->first; point;
           point = point->next) {
        appendPoint(str, format, point == loop->first, &point->vertex);
        if (!point->next) {
          // Close the ring
          appendPoint(str, format, 0, &loop->first->vertex);
        }
      }
      sqlite3_str_appendall(str, close);
    }
    sqlite3_str_appendall(str, close);
  }
  sqlite3_str_appendall(str, json ? "]}" : ")");
  char *text = sqlite3_str_finish(str);
  if (!text) {
    sqlite3_result_error_nomem(context);
    return;
  }
  sqlite3_result_text(context, text, -1, sqlite3_free);
  if (json) {
    sqlite3_result_subtype(context, 'J');
  }
}

/** The end of a group of cells: give their outline. */
static void tmplCellsToMultiPolygonFinal(sqlite3_context *context,
                                         GeometryFormat format) {
  // With a size of 0 this gives what the steps made, and nothing otherwise
  CellSet *set = sqlite3_aggregate_context(context, 0);
  if (!set || set->used == 0) {
    // No cells, so the result is NULL
    return;
  }
  // SQLite does not allocate enough for this many cells
  assert(set->used <= INT_MAX);
  LinkedGeoPolygon polygons;
  H3Error err =
      cellsToLinkedMultiPolygon(set->cells, (int)set->used, &polygons);
  sqlite3_free(set->cells);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultMultiPolygon(context, &polygons, format);
  destroyLinkedMultiPolygon(&polygons);
}

void agg_cellsToMultiPolygonWktFinal(sqlite3_context *context) {
  tmplCellsToMultiPolygonFinal(context, FORMAT_WKT);
}

void agg_cellsToMultiPolygonGeoJsonFinal(sqlite3_context *context) {
  tmplCellsToMultiPolygonFinal(context, FORMAT_GEOJSON);
}
