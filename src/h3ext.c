/**
 * h3-sqlite3
 * Copyright 2022 Isaac Brodsky
 */

#include "h3ext.h"
#include "sqlite3ext.h"
SQLITE_EXTENSION_INIT1
#include <assert.h>
#include <h3/h3api.h>
#include <limits.h>
#include <string.h>

/*
 * Conventions shared by every SQL function in this extension:
 *
 * - A NULL argument gives a NULL result. SQLite returns NULL when a function
 *   returns without setting a result, so the arg* helpers below report a NULL
 *   argument by returning 0 without setting anything.
 * - H3 indexes are accepted as INTEGER or as hexadecimal TEXT. A function that
 *   is given an index and returns one returns it in the form it was given.
 *   Functions that create an index from other values return INTEGER, and have
 *   a variant with a `_string` suffix that returns TEXT.
 * - Latitude and longitude are in degrees.
 * - Errors are reported as "<sql function name>: <message>". The name comes
 *   from the user data pointer given at registration.
 */

/** The finest H3 resolution. */
#define H3EXT_MAX_RES 15

/** Result of reading an H3 index from an SQL value. */
typedef enum {
  INDEX_OK,       /**< The value held an index */
  INDEX_NULL,     /**< The value was NULL */
  INDEX_BAD_TEXT, /**< The value was TEXT but not 1 to 16 hex digits */
  INDEX_BAD_TYPE  /**< The value was a REAL or a BLOB */
} IndexStatus;

/** Fail the SQL function call with `message`, prefixed by its SQL name. */
static void resultError(sqlite3_context *context, const char *message) {
  const char *name = (const char *)sqlite3_user_data(context);
  char *full = sqlite3_mprintf("%s: %s", name, message);
  if (full) {
    sqlite3_result_error(context, full, -1);
    sqlite3_free(full);
  } else {
    sqlite3_result_error_nomem(context);
  }
}

/** Fail the SQL function call with the H3 library's description of `err`. */
static void resultH3Error(sqlite3_context *context, H3Error err) {
  resultError(context, describeH3Error(err));
}

/** Set the result of the SQL function call to an H3 index. */
static void resultIndex(sqlite3_context *context, H3Index index) {
  sqlite3_result_int64(context, (sqlite3_int64)index);
}

/** Set the result of the SQL function call to an H3 index as TEXT. */
static void resultIndexText(sqlite3_context *context, H3Index index) {
  char out[17] = {0};
  H3Error err = h3ToString(index, out, sizeof(out));
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_text(context, out, -1, SQLITE_TRANSIENT);
}

/**
 * Set the result of the SQL function call to an H3 index, in the same form as
 * the index argument `like`: TEXT if that was TEXT, otherwise INTEGER.
 */
static void resultIndexLike(sqlite3_context *context, sqlite3_value *like,
                            H3Index index) {
  if (sqlite3_value_type(like) == SQLITE_TEXT) {
    resultIndexText(context, index);
  } else {
    resultIndex(context, index);
  }
}

/**
 * Parse the text form of an H3 index: 1 to 16 hexadecimal digits and nothing
 * else. This is stricter than stringToH3, which stops at the first character
 * it does not understand and so accepts trailing garbage.
 *
 * @return 1 on success, 0 if the text is not an index.
 */
static int parseIndexText(const unsigned char *text, int length, H3Index *out) {
  if (text == 0 || length < 1 || length > 16) {
    return 0;
  }
  H3Index index = 0;
  for (int i = 0; i < length; i++) {
    unsigned char c = text[i];
    unsigned int digit;
    if (c >= '0' && c <= '9') {
      digit = c - '0';
    } else if (c >= 'a' && c <= 'f') {
      digit = c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
      digit = c - 'A' + 10;
    } else {
      return 0;
    }
    index = (index << 4) | digit;
  }
  *out = index;
  return 1;
}

/** Read an H3 index from an SQL value without reporting errors. */
static IndexStatus indexFromValue(sqlite3_value *value, H3Index *out) {
  switch (sqlite3_value_type(value)) {
  case SQLITE_NULL:
    return INDEX_NULL;
  case SQLITE_INTEGER:
    *out = (H3Index)sqlite3_value_int64(value);
    return INDEX_OK;
  case SQLITE_TEXT: {
    const unsigned char *text = sqlite3_value_text(value);
    int length = sqlite3_value_bytes(value);
    return parseIndexText(text, length, out) ? INDEX_OK : INDEX_BAD_TEXT;
  }
  default:
    return INDEX_BAD_TYPE;
  }
}

/**
 * Read an H3 index argument.
 *
 * @return 1 if `out` was set. 0 if the function should return now, because
 * the argument was NULL or because an error has been reported.
 */
static int argIndex(sqlite3_context *context, sqlite3_value *value,
                    H3Index *out) {
  switch (indexFromValue(value, out)) {
  case INDEX_OK:
    return 1;
  case INDEX_NULL:
    return 0;
  case INDEX_BAD_TEXT:
    resultError(context, "H3 index text must be 1 to 16 hexadecimal digits");
    return 0;
  default:
    resultError(context, "H3 index must be an INTEGER or hexadecimal TEXT");
    return 0;
  }
}

/**
 * Read an integer argument, such as a resolution. Text that holds an integer
 * is accepted. Fractional numbers are not.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argInt(sqlite3_context *context, sqlite3_value *value, int *out) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return 0;
  case SQLITE_INTEGER: {
    sqlite3_int64 v = sqlite3_value_int64(value);
    if (v < INT_MIN || v > INT_MAX) {
      resultError(context, "integer argument is out of range");
      return 0;
    }
    *out = (int)v;
    return 1;
  }
  default:
    resultError(context, "expected an integer argument");
    return 0;
  }
}

/**
 * Read a floating point argument, such as a latitude. Integers and text that
 * holds a number are accepted.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argDouble(sqlite3_context *context, sqlite3_value *value,
                     double *out) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return 0;
  case SQLITE_INTEGER:
  case SQLITE_FLOAT:
    *out = sqlite3_value_double(value);
    return 1;
  default:
    resultError(context, "expected a numeric argument");
    return 0;
  }
}

/**
 * Read a 64 bit integer argument, such as a child position.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argInt64(sqlite3_context *context, sqlite3_value *value,
                    sqlite3_int64 *out) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return 0;
  case SQLITE_INTEGER:
    *out = sqlite3_value_int64(value);
    return 1;
  default:
    resultError(context, "expected an integer argument");
    return 0;
  }
}

/** Units of measurement, in the order used by the unit name arrays below. */
typedef enum { UNIT_KM, UNIT_M, UNIT_RADS, UNIT_COUNT } Unit;

/** Names of the units of length. */
static const char *const LENGTH_UNITS[UNIT_COUNT] = {"km", "m", "rads"};
/** Names of the units of area. */
static const char *const AREA_UNITS[UNIT_COUNT] = {"km2", "m2", "rads2"};

/**
 * Read a unit argument, which must be TEXT equal to one of the first `count`
 * entries of `names`.
 *
 * @return 1 if `out` was set, 0 if the function should return now.
 */
static int argUnit(sqlite3_context *context, sqlite3_value *value,
                   const char *const *names, int count, Unit *out) {
  int type = sqlite3_value_type(value);
  if (type == SQLITE_NULL) {
    return 0;
  }
  if (type == SQLITE_TEXT) {
    const char *text = (const char *)sqlite3_value_text(value);
    for (int i = 0; text && i < count; i++) {
      if (strcmp(text, names[i]) == 0) {
        *out = (Unit)i;
        return 1;
      }
    }
  }
  char *message =
      count == UNIT_COUNT
          ? sqlite3_mprintf("unit must be '%s', '%s' or '%s'", names[0],
                            names[1], names[2])
          : sqlite3_mprintf("unit must be '%s' or '%s'", names[0], names[1]);
  if (message) {
    resultError(context, message);
    sqlite3_free(message);
  } else {
    sqlite3_result_error_nomem(context);
  }
  return 0;
}

/** Shape of the geometry that a boundary is written as. */
typedef enum { GEOMETRY_POLYGON, GEOMETRY_LINESTRING } GeometryType;

/** Text format that a boundary is written in. */
typedef enum { FORMAT_WKT, FORMAT_GEOJSON } GeometryFormat;

/**
 * Set the result of the SQL function call to a boundary, as WKT or GeoJSON
 * text. Coordinates are in degrees, longitude first. A polygon is closed by
 * repeating its first vertex. GeoJSON results are marked as JSON, so that the
 * SQLite JSON functions embed them as objects rather than as strings.
 */
static void resultBoundary(sqlite3_context *context,
                           const CellBoundary *boundary, GeometryType type,
                           GeometryFormat format) {
  int polygon = type == GEOMETRY_POLYGON;
  int json = format == FORMAT_GEOJSON;
  sqlite3_str *str = sqlite3_str_new(sqlite3_context_db_handle(context));
  if (json) {
    sqlite3_str_appendall(
        str, polygon ? "{\"type\":\"Polygon\",\"coordinates\":[["
                     : "{\"type\":\"LineString\",\"coordinates\":[");
  } else {
    sqlite3_str_appendall(str, polygon ? "POLYGON((" : "LINESTRING(");
  }
  // One extra vertex closes a polygon
  int count = boundary->numVerts + (polygon ? 1 : 0);
  for (int i = 0; i < count; i++) {
    const LatLng *vert = &boundary->verts[i % boundary->numVerts];
    // `!` keeps a decimal point on whole numbers, such as 0.0
    sqlite3_str_appendf(str, json ? "%s[%!.15g,%!.15g]" : "%s%!.15g %!.15g",
                        i == 0 ? "" : ",", radsToDegs(vert->lng),
                        radsToDegs(vert->lat));
  }
  if (json) {
    sqlite3_str_appendall(str, polygon ? "]]}" : "]}");
  } else {
    sqlite3_str_appendall(str, polygon ? "))" : ")");
  }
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

/*
 * Implementations shared by SQL functions that differ only in the H3 function
 * they call.
 */

/** f(index) giving a latitude or a longitude in degrees. */
static void indexToLatOrLng(sqlite3_context *context, sqlite3_value **argv,
                            H3Error (*function)(H3Index, LatLng *),
                            int wantLng) {
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  LatLng ll;
  H3Error err = function(index, &ll);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, radsToDegs(wantLng ? ll.lng : ll.lat));
}

/** f(index) giving an index in the same form. */
static void indexToIndex(sqlite3_context *context, sqlite3_value **argv,
                         H3Error (*function)(H3Index, H3Index *)) {
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  H3Index out;
  H3Error err = function(index, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[0], out);
}

/**
 * f(index, n) giving an index. With one SQL argument, n is the resolution of
 * the index plus `inferOffset`.
 */
static void indexIntToIndex(sqlite3_context *context, int argc,
                            sqlite3_value **argv,
                            H3Error (*function)(H3Index, int, H3Index *),
                            int inferOffset) {
  H3Index index;
  int n;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  if (argc == 1) {
    n = getResolution(index) + inferOffset;
  } else if (!argInt(context, argv[1], &n)) {
    return;
  }
  H3Index out;
  H3Error err = function(index, n, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[0], out);
}

/** f(index) giving an int, including 0 or 1 for a predicate. */
static void indexToInt(sqlite3_context *context, sqlite3_value **argv,
                       int (*function)(H3Index)) {
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  sqlite3_result_int(context, function(index));
}

/**
 * Validity checks. Unlike the other functions, a value that cannot be read as
 * an index is reported as not valid rather than as an error.
 */
static void indexIsValid(sqlite3_context *context, sqlite3_value **argv,
                         int (*function)(H3Index)) {
  H3Index index;
  IndexStatus status = indexFromValue(argv[0], &index);
  if (status == INDEX_NULL) {
    return;
  }
  sqlite3_result_int(context, status == INDEX_OK && function(index));
}

/** f(index) giving a boundary. */
static void indexToBoundary(sqlite3_context *context, sqlite3_value **argv,
                            H3Error (*function)(H3Index, CellBoundary *),
                            GeometryType type, GeometryFormat format) {
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  CellBoundary boundary;
  H3Error err = function(index, &boundary);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultBoundary(context, &boundary, type, format);
}

/** f(index, unit) giving an area or a length. */
static void indexToMeasure(sqlite3_context *context, sqlite3_value **argv,
                           const char *const *unitNames,
                           H3Error (*const functions[UNIT_COUNT])(H3Index,
                                                                  double *)) {
  H3Index index;
  Unit unit;
  if (!argIndex(context, argv[0], &index) ||
      !argUnit(context, argv[1], unitNames, UNIT_COUNT, &unit)) {
    return;
  }
  double out;
  H3Error err = functions[unit](index, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, out);
}

/** f(res, unit) giving an average area or length. H3 has no radians form. */
static void resToMeasure(sqlite3_context *context, sqlite3_value **argv,
                         const char *const *unitNames,
                         H3Error (*const functions[2])(int, double *)) {
  int res;
  Unit unit;
  if (!argInt(context, argv[0], &res) ||
      !argUnit(context, argv[1], unitNames, 2, &unit)) {
    return;
  }
  double out;
  H3Error err = functions[unit](res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, out);
}

/* Indexing */

/** The cell containing a point, as INTEGER or as TEXT. */
static void latLngToCellResult(sqlite3_context *context, sqlite3_value **argv,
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

static void sql_latLngToCell(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 3);
  latLngToCellResult(context, argv, 0);
}

static void sql_latLngToCellString(sqlite3_context *context, int argc,
                                   sqlite3_value **argv) {
  assert(argc == 3);
  latLngToCellResult(context, argv, 1);
}

static void sql_cellToLat(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  indexToLatOrLng(context, argv, cellToLatLng, 0);
}

static void sql_cellToLng(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 1);
  indexToLatOrLng(context, argv, cellToLatLng, 1);
}

static void sql_cellToBoundaryWkt(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1);
  indexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON, FORMAT_WKT);
}

static void sql_cellToBoundaryGeoJson(sqlite3_context *context, int argc,
                                      sqlite3_value **argv) {
  assert(argc == 1);
  indexToBoundary(context, argv, cellToBoundary, GEOMETRY_POLYGON,
                  FORMAT_GEOJSON);
}

/* Inspection */

static void sql_getResolution(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  indexToInt(context, argv, getResolution);
}

static void sql_getBaseCellNumber(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1);
  indexToInt(context, argv, getBaseCellNumber);
}

static void sql_getIndexDigit(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 2);
  H3Index index;
  int res;
  if (!argIndex(context, argv[0], &index) || !argInt(context, argv[1], &res)) {
    return;
  }
  int out;
  H3Error err = getIndexDigit(index, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, out);
}

/**
 * h3_construct_cell(res, baseCellNumber, digit1, ..., digitRes). Takes one
 * digit argument for each resolution from 1 to res.
 */
static void constructCellResult(sqlite3_context *context, int argc,
                                sqlite3_value **argv, int asText) {
  int res, baseCellNumber;
  int digits[H3EXT_MAX_RES] = {0};
  if (argc < 2) {
    resultError(context, "expected a resolution, a base cell number and one "
                         "digit for each resolution");
    return;
  }
  if (!argInt(context, argv[0], &res) ||
      !argInt(context, argv[1], &baseCellNumber)) {
    return;
  }
  if (res < 0 || res > H3EXT_MAX_RES) {
    resultH3Error(context, E_RES_DOMAIN);
    return;
  }
  if (argc != 2 + res) {
    resultError(context, "expected one digit for each resolution");
    return;
  }
  for (int i = 0; i < res; i++) {
    if (!argInt(context, argv[2 + i], &digits[i])) {
      return;
    }
  }
  H3Index out;
  H3Error err = constructCell(res, baseCellNumber, digits, &out);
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

static void sql_constructCell(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  constructCellResult(context, argc, argv, 0);
}

static void sql_constructCellString(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  constructCellResult(context, argc, argv, 1);
}

/** Always returns INTEGER. Also accepts an INTEGER, returned unchanged. */
static void sql_stringToH3(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndex(context, index);
}

/** Always returns TEXT. Also accepts TEXT, returned in lower case. */
static void sql_h3ToString(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  resultIndexText(context, index);
}

static void sql_isValidCell(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  indexIsValid(context, argv, isValidCell);
}

static void sql_isValidIndex(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1);
  indexIsValid(context, argv, isValidIndex);
}

static void sql_isResClassIII(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  indexToInt(context, argv, isResClassIII);
}

static void sql_isPentagon(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  indexToInt(context, argv, isPentagon);
}

static void sql_maxFaceCount(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1);
  H3Index index;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  int out;
  H3Error err = maxFaceCount(index, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, out);
}

/* Hierarchy */

/** With one argument, the parent resolution is one coarser than the cell. */
static void sql_cellToParent(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  indexIntToIndex(context, argc, argv, cellToParent, -1);
}

/** With one argument, the child resolution is one finer than the cell. */
static void sql_cellToCenterChild(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  indexIntToIndex(context, argc, argv, cellToCenterChild, 1);
}

/** With one argument, the child resolution is one finer than the cell. */
static void sql_cellToChildrenSize(sqlite3_context *context, int argc,
                                   sqlite3_value **argv) {
  assert(argc == 1 || argc == 2);
  H3Index index;
  int res;
  if (!argIndex(context, argv[0], &index)) {
    return;
  }
  if (argc == 1) {
    res = getResolution(index) + 1;
  } else if (!argInt(context, argv[1], &res)) {
    return;
  }
  int64_t out;
  H3Error err = cellToChildrenSize(index, res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

static void sql_cellToChildPos(sqlite3_context *context, int argc,
                               sqlite3_value **argv) {
  assert(argc == 2);
  H3Index child;
  int parentRes;
  if (!argIndex(context, argv[0], &child) ||
      !argInt(context, argv[1], &parentRes)) {
    return;
  }
  int64_t out;
  H3Error err = cellToChildPos(child, parentRes, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

static void sql_childPosToCell(sqlite3_context *context, int argc,
                               sqlite3_value **argv) {
  assert(argc == 3);
  sqlite3_int64 childPos;
  H3Index parent;
  int childRes;
  if (!argInt64(context, argv[0], &childPos) ||
      !argIndex(context, argv[1], &parent) ||
      !argInt(context, argv[2], &childRes)) {
    return;
  }
  H3Index out;
  H3Error err = childPosToCell(childPos, parent, childRes, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[1], out);
}

/* Traversal */

static void sql_gridDistance(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &destination)) {
    return;
  }
  int64_t out;
  H3Error err = gridDistance(origin, destination, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

static void sql_areNeighborCells(sqlite3_context *context, int argc,
                                 sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &destination)) {
    return;
  }
  int out;
  H3Error err = areNeighborCells(origin, destination, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, out);
}

/** The I or the J coordinate of a cell, relative to an origin cell. */
static void cellToLocalIOrJ(sqlite3_context *context, sqlite3_value **argv,
                            int wantJ) {
  H3Index origin, index;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &index)) {
    return;
  }
  CoordIJ ij;
  H3Error err = cellToLocalIj(origin, index, 0, &ij);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, wantJ ? ij.j : ij.i);
}

static void sql_cellToLocalI(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  cellToLocalIOrJ(context, argv, 0);
}

static void sql_cellToLocalJ(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  cellToLocalIOrJ(context, argv, 1);
}

static void sql_localIjToCell(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 3);
  H3Index origin;
  CoordIJ ij;
  if (!argIndex(context, argv[0], &origin) ||
      !argInt(context, argv[1], &ij.i) || !argInt(context, argv[2], &ij.j)) {
    return;
  }
  H3Index out;
  H3Error err = localIjToCell(origin, &ij, 0, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[0], out);
}

/* Directed edges */

static void sql_cellsToDirectedEdge(sqlite3_context *context, int argc,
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

static void sql_isValidDirectedEdge(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  assert(argc == 1);
  indexIsValid(context, argv, isValidDirectedEdge);
}

static void sql_getDirectedEdgeOrigin(sqlite3_context *context, int argc,
                                      sqlite3_value **argv) {
  assert(argc == 1);
  indexToIndex(context, argv, getDirectedEdgeOrigin);
}

static void sql_getDirectedEdgeDestination(sqlite3_context *context, int argc,
                                           sqlite3_value **argv) {
  assert(argc == 1);
  indexToIndex(context, argv, getDirectedEdgeDestination);
}

static void sql_reverseDirectedEdge(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  assert(argc == 1);
  indexToIndex(context, argv, reverseDirectedEdge);
}

static void sql_directedEdgeToBoundaryWkt(sqlite3_context *context, int argc,
                                          sqlite3_value **argv) {
  assert(argc == 1);
  indexToBoundary(context, argv, directedEdgeToBoundary, GEOMETRY_LINESTRING,
                  FORMAT_WKT);
}

static void sql_directedEdgeToBoundaryGeoJson(sqlite3_context *context,
                                              int argc, sqlite3_value **argv) {
  assert(argc == 1);
  indexToBoundary(context, argv, directedEdgeToBoundary, GEOMETRY_LINESTRING,
                  FORMAT_GEOJSON);
}

/* Vertexes */

static void sql_cellToVertex(sqlite3_context *context, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  indexIntToIndex(context, argc, argv, cellToVertex, 0);
}

static void sql_vertexToLat(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  indexToLatOrLng(context, argv, vertexToLatLng, 0);
}

static void sql_vertexToLng(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  indexToLatOrLng(context, argv, vertexToLatLng, 1);
}

static void sql_isValidVertex(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 1);
  indexIsValid(context, argv, isValidVertex);
}

/* Measurement */

/** h3_cell_area(cell, unit), where unit is 'km2', 'm2' or 'rads2'. */
static void sql_cellArea(sqlite3_context *context, int argc,
                         sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT])(H3Index, double *) = {
      [UNIT_KM] = cellAreaKm2,
      [UNIT_M] = cellAreaM2,
      [UNIT_RADS] = cellAreaRads2,
  };
  indexToMeasure(context, argv, AREA_UNITS, functions);
}

/** h3_edge_length(edge, unit), where unit is 'km', 'm' or 'rads'. */
static void sql_edgeLength(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[UNIT_COUNT])(H3Index, double *) = {
      [UNIT_KM] = edgeLengthKm,
      [UNIT_M] = edgeLengthM,
      [UNIT_RADS] = edgeLengthRads,
  };
  indexToMeasure(context, argv, LENGTH_UNITS, functions);
}

/** h3_get_hexagon_area_avg(res, unit), where unit is 'km2' or 'm2'. */
static void sql_getHexagonAreaAvg(sqlite3_context *context, int argc,
                                  sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[2])(int, double *) = {
      [UNIT_KM] = getHexagonAreaAvgKm2,
      [UNIT_M] = getHexagonAreaAvgM2,
  };
  resToMeasure(context, argv, AREA_UNITS, functions);
}

/** h3_get_hexagon_edge_length_avg(res, unit), where unit is 'km' or 'm'. */
static void sql_getHexagonEdgeLengthAvg(sqlite3_context *context, int argc,
                                        sqlite3_value **argv) {
  assert(argc == 2);
  static H3Error (*const functions[2])(int, double *) = {
      [UNIT_KM] = getHexagonEdgeLengthAvgKm,
      [UNIT_M] = getHexagonEdgeLengthAvgM,
  };
  resToMeasure(context, argv, LENGTH_UNITS, functions);
}

/**
 * h3_great_circle_distance(lat1, lng1, lat2, lng2, unit), where the
 * coordinates are in degrees and unit is 'km', 'm' or 'rads'.
 */
static void sql_greatCircleDistance(sqlite3_context *context, int argc,
                                    sqlite3_value **argv) {
  assert(argc == 5);
  double coords[4];
  Unit unit;
  for (int i = 0; i < 4; i++) {
    if (!argDouble(context, argv[i], &coords[i])) {
      return;
    }
  }
  if (!argUnit(context, argv[4], LENGTH_UNITS, UNIT_COUNT, &unit)) {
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

/* Miscellaneous */

static void sql_getNumCells(sqlite3_context *context, int argc,
                            sqlite3_value **argv) {
  assert(argc == 1);
  int res;
  if (!argInt(context, argv[0], &res)) {
    return;
  }
  int64_t out;
  H3Error err = getNumCells(res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

static void sql_res0CellCount(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv;
  sqlite3_result_int(context, res0CellCount());
}

static void sql_pentagonCount(sqlite3_context *context, int argc,
                              sqlite3_value **argv) {
  assert(argc == 0);
  (void)argv;
  sqlite3_result_int(context, pentagonCount());
}

static void sql_degsToRads(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  double degrees;
  if (!argDouble(context, argv[0], &degrees)) {
    return;
  }
  sqlite3_result_double(context, degsToRads(degrees));
}

static void sql_radsToDegs(sqlite3_context *context, int argc,
                           sqlite3_value **argv) {
  assert(argc == 1);
  double radians;
  if (!argDouble(context, argv[0], &radians)) {
    return;
  }
  sqlite3_result_double(context, radsToDegs(radians));
}

/** An SQL function provided by this extension. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  void (*function)(sqlite3_context *, int, sqlite3_value **);
  int argc;  /**< Number of arguments, or -1 for any number */
  int flags; /**< Function flags in addition to the ones all functions have */
} H3ExtFunction;

/*
 * Flag for functions that mark their result as JSON. Versions of SQLite that
 * do not have the flag do not need it.
 */
#ifdef SQLITE_RESULT_SUBTYPE
#define H3EXT_RESULT_SUBTYPE SQLITE_RESULT_SUBTYPE
#else
#define H3EXT_RESULT_SUBTYPE 0
#endif

/**
 * Every SQL function in the extension. A name appears more than once when the
 * function accepts different numbers of arguments.
 */
static const H3ExtFunction h3extFunctions[] = {
    // Indexing
    {"h3_latlng_to_cell", sql_latLngToCell, 3, 0},
    {"h3_latlng_to_cell_string", sql_latLngToCellString, 3, 0},
    {"h3_cell_to_lat", sql_cellToLat, 1, 0},
    {"h3_cell_to_lng", sql_cellToLng, 1, 0},
    {"h3_cell_to_boundary_wkt", sql_cellToBoundaryWkt, 1, 0},
    {"h3_cell_to_boundary_geojson", sql_cellToBoundaryGeoJson, 1,
     H3EXT_RESULT_SUBTYPE},
    // Inspection
    {"h3_get_resolution", sql_getResolution, 1, 0},
    {"h3_get_base_cell_number", sql_getBaseCellNumber, 1, 0},
    {"h3_get_index_digit", sql_getIndexDigit, 2, 0},
    {"h3_construct_cell", sql_constructCell, -1, 0},
    {"h3_construct_cell_string", sql_constructCellString, -1, 0},
    {"h3_string_to_h3", sql_stringToH3, 1, 0},
    {"h3_h3_to_string", sql_h3ToString, 1, 0},
    {"h3_is_valid_cell", sql_isValidCell, 1, 0},
    {"h3_is_valid_index", sql_isValidIndex, 1, 0},
    {"h3_is_res_class_iii", sql_isResClassIII, 1, 0},
    {"h3_is_pentagon", sql_isPentagon, 1, 0},
    {"h3_max_face_count", sql_maxFaceCount, 1, 0},
    // Hierarchy
    {"h3_cell_to_parent", sql_cellToParent, 1, 0},
    {"h3_cell_to_parent", sql_cellToParent, 2, 0},
    {"h3_cell_to_center_child", sql_cellToCenterChild, 1, 0},
    {"h3_cell_to_center_child", sql_cellToCenterChild, 2, 0},
    {"h3_cell_to_children_size", sql_cellToChildrenSize, 1, 0},
    {"h3_cell_to_children_size", sql_cellToChildrenSize, 2, 0},
    {"h3_cell_to_child_pos", sql_cellToChildPos, 2, 0},
    {"h3_child_pos_to_cell", sql_childPosToCell, 3, 0},
    // Traversal
    {"h3_grid_distance", sql_gridDistance, 2, 0},
    {"h3_are_neighbor_cells", sql_areNeighborCells, 2, 0},
    {"h3_cell_to_local_i", sql_cellToLocalI, 2, 0},
    {"h3_cell_to_local_j", sql_cellToLocalJ, 2, 0},
    {"h3_local_ij_to_cell", sql_localIjToCell, 3, 0},
    // Directed edges
    {"h3_cells_to_directed_edge", sql_cellsToDirectedEdge, 2, 0},
    {"h3_is_valid_directed_edge", sql_isValidDirectedEdge, 1, 0},
    {"h3_get_directed_edge_origin", sql_getDirectedEdgeOrigin, 1, 0},
    {"h3_get_directed_edge_destination", sql_getDirectedEdgeDestination, 1, 0},
    {"h3_reverse_directed_edge", sql_reverseDirectedEdge, 1, 0},
    {"h3_directed_edge_to_boundary_wkt", sql_directedEdgeToBoundaryWkt, 1, 0},
    {"h3_directed_edge_to_boundary_geojson", sql_directedEdgeToBoundaryGeoJson,
     1, H3EXT_RESULT_SUBTYPE},
    // Vertexes
    {"h3_cell_to_vertex", sql_cellToVertex, 2, 0},
    {"h3_vertex_to_lat", sql_vertexToLat, 1, 0},
    {"h3_vertex_to_lng", sql_vertexToLng, 1, 0},
    {"h3_is_valid_vertex", sql_isValidVertex, 1, 0},
    // Measurement
    {"h3_cell_area", sql_cellArea, 2, 0},
    {"h3_edge_length", sql_edgeLength, 2, 0},
    {"h3_get_hexagon_area_avg", sql_getHexagonAreaAvg, 2, 0},
    {"h3_get_hexagon_edge_length_avg", sql_getHexagonEdgeLengthAvg, 2, 0},
    {"h3_great_circle_distance", sql_greatCircleDistance, 5, 0},
    // Miscellaneous
    {"h3_get_num_cells", sql_getNumCells, 1, 0},
    {"h3_res0_cell_count", sql_res0CellCount, 0, 0},
    {"h3_pentagon_count", sql_pentagonCount, 0, 0},
    {"h3_degs_to_rads", sql_degsToRads, 1, 0},
    {"h3_rads_to_degs", sql_radsToDegs, 1, 0},
};

#ifdef _WIN32
__declspec(dllexport)
#endif
int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                      const sqlite3_api_routines *pApi) {
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg; /* Unused parameter */
  int count = sizeof(h3extFunctions) / sizeof(h3extFunctions[0]);
  for (int i = 0; i < count; i++) {
    const H3ExtFunction *f = &h3extFunctions[i];
    int rc = sqlite3_create_function(db, f->name, f->argc,
                                     SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                         SQLITE_DETERMINISTIC | f->flags,
                                     (void *)f->name, f->function, 0, 0);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  return SQLITE_OK;
}
