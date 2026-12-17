/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file common.c
 * @brief Reading arguments and setting results, shared by the SQL functions.
 */

#include "common.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/*
 * Memory for the H3 library, which allocates through these functions. A size
 * of 0 is made 1, as SQLite gives 0 for an empty allocation, which H3 would
 * take for a failed one.
 *
 * The functions handle any request, but the H3 functions that the extension
 * calls do not make every kind, so the tests cannot reach some paths: they
 * never ask for 0 bytes, never for a calloc that overflows a 64 bit size_t,
 * and only cellsToMultiPolygon, which the extension does not use, calls
 * realloc.
 */

void *h3ext_malloc(size_t size) {
  return sqlite3_malloc64(size ? (sqlite3_uint64)size : 1); // LCOV_EXCL_BR_LINE
}

void *h3ext_calloc(size_t num, size_t size) {
  if (size != 0 && num > SIZE_MAX / size) { // LCOV_EXCL_BR_LINE
    return 0;                               // LCOV_EXCL_LINE
  }
  size_t total = num * size;
  void *memory = h3ext_malloc(total);
  if (memory) {
    memset(memory, 0, total);
  }
  return memory;
}

// LCOV_EXCL_START
void *h3ext_realloc(void *ptr, size_t size) {
  return sqlite3_realloc64(ptr, size ? (sqlite3_uint64)size : 1);
}
// LCOV_EXCL_STOP

void h3ext_free(void *ptr) { sqlite3_free(ptr); }

/**
 * The message for an H3 error: the H3 library's description of it, except
 * that a failed allocation is described as the extension's own are.
 */
const char *h3ErrorMessage(H3Error err) {
  return err == E_MEMORY_ALLOC ? "not enough memory" : describeH3Error(err);
}

/** Fail the SQL function call with `message`, prefixed by its SQL name. */
void resultError(sqlite3_context *context, const char *message) {
  const char *name = (const char *)sqlite3_user_data(context);
  char *full = sqlite3_mprintf("%s: %s", name, message);
  if (full) {
    sqlite3_result_error(context, full, -1);
    sqlite3_free(full);
  } else {
    sqlite3_result_error_nomem(context);
  }
}

/** Fail the SQL function call with the message for H3 error `err`. */
void resultH3Error(sqlite3_context *context, H3Error err) {
  resultError(context, h3ErrorMessage(err));
}

/** Set the result of the SQL function call to an H3 index. */
void resultIndex(sqlite3_context *context, H3Index index) {
  sqlite3_result_int64(context, (sqlite3_int64)index);
}

/** Set the result of the SQL function call to an H3 index as TEXT. */
void resultIndexText(sqlite3_context *context, H3Index index) {
  char out[17] = {0};
  /* h3ToString fails only when the buffer is too small, and this one is not. */
  H3Error err = h3ToString(index, out, sizeof(out));
  if (err) {                     // LCOV_EXCL_BR_LINE
    assert(false);               // LCOV_EXCL_LINE
    resultH3Error(context, err); // LCOV_EXCL_LINE
    return;                      // LCOV_EXCL_LINE
  }
  sqlite3_result_text(context, out, -1, SQLITE_TRANSIENT);
}

/** Set the result of the SQL function call to an H3 index in `form`. */
void resultIndexAs(sqlite3_context *context, IndexForm form, H3Index index) {
  if (form == INDEX_AS_TEXT) {
    resultIndexText(context, index);
  } else {
    resultIndex(context, index);
  }
}

/**
 * Set the result of the SQL function call to an H3 index, in the same form as
 * the index argument `like`: TEXT if that was TEXT, otherwise INTEGER.
 */
void resultIndexLike(sqlite3_context *context, sqlite3_value *like,
                     H3Index index) {
  resultIndexAs(context,
                sqlite3_value_type(like) == SQLITE_TEXT ? INDEX_AS_TEXT
                                                        : INDEX_AS_INTEGER,
                index);
}

/**
 * Parse the text form of an H3 index: 1 to 16 hexadecimal digits and nothing
 * else. This is stricter than stringToH3, which stops at the first character
 * it does not understand and so accepts trailing garbage.
 *
 * @return 1 on success, 0 if the text is not an index.
 */
int parseIndexText(const unsigned char *text, int length, H3Index *out) {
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
IndexStatus indexFromValue(sqlite3_value *value, H3Index *out) {
  switch (sqlite3_value_type(value)) {
  case SQLITE_NULL:
    return INDEX_NULL;
  case SQLITE_INTEGER:
    *out = (H3Index)sqlite3_value_int64(value);
    return INDEX_OK;
  case SQLITE_TEXT: {
    // SQLite allocates a copy of text that is not stored as UTF-8
    const unsigned char *text = sqlite3_value_text(value);
    if (!text) {
      return INDEX_NO_MEMORY;
    }
    int length = sqlite3_value_bytes(value);
    return parseIndexText(text, length, out) ? INDEX_OK : INDEX_BAD_TEXT;
  }
  default:
    return INDEX_BAD_TYPE;
  }
}

/**
 * Read an H3 index from an SQL value that is an argument.
 *
 * @return ARG_OK if `out` was set, ARG_NULL if the value was NULL, or
 * ARG_ERROR if it is not an index, in which case `message` will be set.
 */
ArgStatus readIndex(sqlite3_value *value, H3Index *out, const char **message) {
  switch (indexFromValue(value, out)) {
  case INDEX_OK:
    return ARG_OK;
  case INDEX_NULL:
    return ARG_NULL;
  case INDEX_BAD_TEXT:
    *message = "H3 index text must be 1 to 16 hexadecimal digits";
    return ARG_ERROR;
  case INDEX_NO_MEMORY:
    *message = "not enough memory for the H3 index text";
    return ARG_ERROR;
  default:
    *message = "H3 index must be an INTEGER or hexadecimal TEXT";
    return ARG_ERROR;
  }
}

/**
 * Read an integer, such as a resolution, from an SQL value that is an
 * argument. Text that holds an integer is accepted. Decimals are not accepted.
 *
 * @return ARG_OK if `out` was set, ARG_NULL if the value was NULL, or
 * ARG_ERROR if it is not an integer, in which case `message` will be set.
 */
ArgStatus readInt(sqlite3_value *value, int *out, const char **message) {
  switch (sqlite3_value_numeric_type(value)) {
  case SQLITE_NULL:
    return ARG_NULL;
  case SQLITE_INTEGER: {
    sqlite3_int64 v = sqlite3_value_int64(value);
    if (v < INT_MIN || v > INT_MAX) {
      *message = "integer argument is out of range";
      return ARG_ERROR;
    }
    *out = (int)v;
    return ARG_OK;
  }
  default:
    *message = "expected an integer argument";
    return ARG_ERROR;
  }
}

/**
 * Read an H3 index argument.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `context`.
 */
int argIndex(sqlite3_context *context, sqlite3_value *value, H3Index *out) {
  const char *message;
  ArgStatus status = readIndex(value, out, &message);
  if (status == ARG_ERROR) {
    resultError(context, message);
  }
  return status == ARG_OK;
}

/**
 * Read an integer argument, such as a resolution.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `context`.
 */
int argInt(sqlite3_context *context, sqlite3_value *value, int *out) {
  const char *message;
  ArgStatus status = readInt(value, out, &message);
  if (status == ARG_ERROR) {
    resultError(context, message);
  }
  return status == ARG_OK;
}

/**
 * Read a floating point argument, such as a latitude. Integers and text that
 * holds a number are accepted.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `context`.
 */
int argDouble(sqlite3_context *context, sqlite3_value *value, double *out) {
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
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `context`.
 */
int argInt64(sqlite3_context *context, sqlite3_value *value,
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

const UnitSet LENGTH_UNITS = {{"km", "m", "rads"},
                              {NULL},
                              UNIT_COUNT,
                              "unit must be 'km', 'm' or 'rads'"};

const UnitSet AREA_UNITS = {{"km2", "m2", "rads2"},
                            {"km^2", "m^2", "rads^2"},
                            UNIT_COUNT,
                            "unit must be 'km^2', 'm^2' or 'rads^2'"};

const UnitSet LENGTH_UNITS_NO_RADS = {
    {"km", "m"}, {NULL}, UNIT_COUNT_NO_RADS, "unit must be 'km' or 'm'"};

const UnitSet AREA_UNITS_NO_RADS = {{"km2", "m2"},
                                    {"km^2", "m^2"},
                                    UNIT_COUNT_NO_RADS,
                                    "unit must be 'km^2' or 'm^2'"};

/**
 * Read a unit argument, which must be TEXT naming one of `units`, by its name
 * or its alternate name.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `context`.
 */
int argUnit(sqlite3_context *context, sqlite3_value *value,
            const UnitSet *units, Unit *out) {
  int type = sqlite3_value_type(value);
  if (type == SQLITE_NULL) {
    return 0;
  }
  if (type == SQLITE_TEXT) {
    const char *text = (const char *)sqlite3_value_text(value);
    if (!text) {
      // SQLite could not allocate a copy of text that is not stored as UTF-8
      sqlite3_result_error_nomem(context);
      return 0;
    }
    for (int i = 0; i < units->count; i++) {
      const char *alt = units->altNames[i];
      if (strcmp(text, units->names[i]) == 0 ||
          (alt && strcmp(text, alt) == 0)) {
        *out = (Unit)i;
        return 1;
      }
    }
  }
  resultError(context, units->message);
  return 0;
}

/** The text around the coordinates of a geometry, by `GeometryType`. */
static const char *const WKT_OPEN[] = {"POINT(", "LINESTRING(", "POLYGON(("};
static const char *const WKT_CLOSE[] = {")", ")", "))"};
static const char *const GEOJSON_OPEN[] = {
    "{\"type\":\"Point\",\"coordinates\":",
    "{\"type\":\"LineString\",\"coordinates\":[",
    "{\"type\":\"Polygon\",\"coordinates\":[["};
static const char *const GEOJSON_CLOSE[] = {"}", "]}", "]]}"};

/**
 * Set the result of the SQL function call to a geometry, as WKT or GeoJSON
 * text. GeoJSON results are marked as JSON, so that the SQLite JSON functions
 * embed them as objects rather than as strings.
 */
static void resultBoundaryText(sqlite3_context *context,
                               const CellBoundary *boundary, GeometryType type,
                               int json) {
  int polygon = type == GEOMETRY_POLYGON;
  sqlite3_str *str = sqlite3_str_new(sqlite3_context_db_handle(context));
  sqlite3_str_appendall(str, json ? GEOJSON_OPEN[type] : WKT_OPEN[type]);
  // One extra vertex closes a polygon
  int count = boundary->numVerts + (polygon ? 1 : 0);
  for (int i = 0; i < count; i++) {
    const LatLng *vert = &boundary->verts[i % boundary->numVerts];
    // `!` keeps a decimal point on whole numbers, such as 0.0
    sqlite3_str_appendf(str, json ? "%s[%!.15g,%!.15g]" : "%s%!.15g %!.15g",
                        i == 0 ? "" : ",", radsToDegs(vert->lng),
                        radsToDegs(vert->lat));
  }
  sqlite3_str_appendall(str, json ? GEOJSON_CLOSE[type] : WKT_CLOSE[type]);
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

/** SRID of WGS 84 longitude and latitude, which geometries are written in. */
#define SRID_WGS84 4326

/** Geometry type codes of the binary formats, by `GeometryType`. */
static const uint32_t BINARY_TYPE[] = {1, 2, 3};

/**
 * Size in bytes of the largest binary boundary, which is a GeoPackage one:
 * its header of 40 bytes, then as WKB the byte order mark, the geometry type,
 * a ring count, a point count and the points of a closed polygon.
 */
#define BINARY_BOUNDARY_MAX                                                    \
  (40 + 1 + 4 + 4 + 4 + (MAX_CELL_BNDRY_VERTS + 1) * 16)

/** Write a byte and return the position after it. */
static unsigned char *putByte(unsigned char *out, unsigned char value) {
  *out = value;
  return out + 1;
}

/** Write a 32 bit integer, little endian, and return the position after it. */
static unsigned char *putUint32(unsigned char *out, uint32_t value) {
  for (int i = 0; i < 4; i++) {
    out[i] = (unsigned char)(value >> (8 * i));
  }
  return out + 4;
}

/** Write an IEEE 754 double, little endian, and return the position after. */
static unsigned char *putDouble(unsigned char *out, double value) {
  union {
    double value;
    uint64_t bits;
  } pun = {.value = value};
  for (int i = 0; i < 8; i++) {
    out[i] = (unsigned char)(pun.bits >> (8 * i));
  }
  return out + 8;
}

/**
 * Set the result of the SQL function call to a geometry, as a WKB, SpatiaLite
 * or GeoPackage BLOB. Each is written little endian on every platform, so
 * that the same index gives the same bytes.
 *
 * WKB is a byte order mark, the geometry type and the geometry. A SpatiaLite
 * BLOB instead begins with a header holding the SRID and the bounding box,
 * and has an end marker. A GeoPackage BLOB is a header holding the SRS and
 * the bounding box, followed by the whole WKB. The geometry itself is the
 * same in all of them: for a polygon the number of rings, then for each line
 * the number of points followed by the points. A point is its coordinates
 * alone.
 *
 * A GeoPackage point has no bounding box, which the format allows, and is
 * how GDAL writes one.
 */
static void resultBoundaryBinary(sqlite3_context *context,
                                 const CellBoundary *boundary,
                                 GeometryType type, GeometryFormat format) {
  int point = type == GEOMETRY_POINT;
  int polygon = type == GEOMETRY_POLYGON;
  int spatialite = format == FORMAT_SPATIALITE;
  int geopackage = format == FORMAT_GEOPACKAGE;
  unsigned char buffer[BINARY_BOUNDARY_MAX];
  unsigned char *out = buffer;
  // One extra vertex closes a polygon
  int count = boundary->numVerts + (polygon ? 1 : 0);

  if (spatialite || geopackage) {
    double minLng = radsToDegs(boundary->verts[0].lng);
    double minLat = radsToDegs(boundary->verts[0].lat);
    double maxLng = minLng;
    double maxLat = minLat;
    for (int i = 1; i < boundary->numVerts; i++) {
      double lng = radsToDegs(boundary->verts[i].lng);
      double lat = radsToDegs(boundary->verts[i].lat);
      minLng = lng < minLng ? lng : minLng;
      maxLng = lng > maxLng ? lng : maxLng;
      minLat = lat < minLat ? lat : minLat;
      maxLat = lat > maxLat ? lat : maxLat;
    }
    if (spatialite) {
      out = putByte(out, 0x00); // Start
      out = putByte(out, 0x01); // Little endian
      out = putUint32(out, SRID_WGS84);
      out = putDouble(out, minLng);
      out = putDouble(out, minLat);
      out = putDouble(out, maxLng);
      out = putDouble(out, maxLat);
      out = putByte(out, 0x7c); // End of the bounding box
    } else {
      out = putByte(out, 'G');
      out = putByte(out, 'P');
      out = putByte(out, 0x00); // Version 1
      // Little endian, and the kind of bounding box: none, or of X and Y
      out = putByte(out, point ? 0x01 : 0x03);
      out = putUint32(out, SRID_WGS84);
      if (!point) {
        out = putDouble(out, minLng);
        out = putDouble(out, maxLng);
        out = putDouble(out, minLat);
        out = putDouble(out, maxLat);
      }
    }
  }
  if (!spatialite) {
    out = putByte(out, 0x01); // Little endian
  }
  out = putUint32(out, BINARY_TYPE[type]);
  if (polygon) {
    out = putUint32(out, 1); // Rings
  }
  if (!point) {
    out = putUint32(out, (uint32_t)count);
  }
  for (int i = 0; i < count; i++) {
    const LatLng *vert = &boundary->verts[i % boundary->numVerts];
    out = putDouble(out, radsToDegs(vert->lng));
    out = putDouble(out, radsToDegs(vert->lat));
  }
  if (spatialite) {
    out = putByte(out, 0xfe); // End
  }
  assert(out - buffer <= BINARY_BOUNDARY_MAX);
  sqlite3_result_blob(context, buffer, (int)(out - buffer), SQLITE_TRANSIENT);
}

/**
 * Set the result of the SQL function call to a boundary, in one of the text
 * or binary formats. Coordinates are in degrees, longitude first. A polygon
 * is closed by repeating its first vertex.
 */
void resultBoundary(sqlite3_context *context, const CellBoundary *boundary,
                    GeometryType type, GeometryFormat format) {
  if (format == FORMAT_WKT || format == FORMAT_GEOJSON) {
    resultBoundaryText(context, boundary, type, format == FORMAT_GEOJSON);
  } else {
    resultBoundaryBinary(context, boundary, type, format);
  }
}

/**
 * Set the result of the SQL function call to a point, in one of the text or
 * binary formats. Coordinates are in degrees, longitude first.
 */
void resultPoint(sqlite3_context *context, const LatLng *point,
                 GeometryFormat format) {
  CellBoundary boundary = {.numVerts = 1, .verts = {*point}};
  resultBoundary(context, &boundary, GEOMETRY_POINT, format);
}

/*
 * Shared body template of SQL functions.
 */

/** f(index) giving a latitude or a longitude in degrees. */
void tmplIndexToLatOrLng(sqlite3_context *context, sqlite3_value **argv,
                         H3Error (*function)(H3Index, LatLng *),
                         Coordinate coordinate) {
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
  sqlite3_result_double(
      context, radsToDegs(coordinate == COORDINATE_LNG ? ll.lng : ll.lat));
}

/** f(index) giving an index in the same form. */
void tmplIndexToIndex(sqlite3_context *context, sqlite3_value **argv,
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
 * f(index, n) giving an index.
 *
 * The SQL function may be called without n when n is a resolution. It then
 * defaults to the resolution of the index plus `inferOffset`: -1 for the
 * parent, 1 for a child.
 */
void tmplIndexIntToIndex(sqlite3_context *context, int argc,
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
void tmplIndexToInt(sqlite3_context *context, sqlite3_value **argv,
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
void tmplIndexIsValid(sqlite3_context *context, sqlite3_value **argv,
                      int (*function)(H3Index)) {
  H3Index index;
  IndexStatus status = indexFromValue(argv[0], &index);
  if (status == INDEX_NULL) {
    return;
  }
  if (status == INDEX_NO_MEMORY) {
    // Not known to be invalid, as the value could not be read
    sqlite3_result_error_nomem(context);
    return;
  }
  sqlite3_result_int(context, status == INDEX_OK && function(index));
}

/** f(index) giving a point. */
void tmplIndexToPoint(sqlite3_context *context, sqlite3_value **argv,
                      H3Error (*function)(H3Index, LatLng *),
                      GeometryFormat format) {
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
  resultPoint(context, &ll, format);
}

/** f(index) giving a boundary. */
void tmplIndexToBoundary(sqlite3_context *context, sqlite3_value **argv,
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

/** f(index) giving an area or a length, where f is chosen by the unit. */
void tmplIndexToMeasure(sqlite3_context *context, sqlite3_value **argv,
                        const UnitSet *units, H3Error (*km)(H3Index, double *),
                        H3Error (*m)(H3Index, double *),
                        H3Error (*rads)(H3Index, double *)) {
  assert(units->count == UNIT_COUNT);
  H3Index index;
  Unit unit;
  if (!argIndex(context, argv[0], &index) ||
      !argUnit(context, argv[1], units, &unit)) {
    return;
  }
  double out;
  H3Error err = (unit == UNIT_KM ? km : unit == UNIT_M ? m : rads)(index, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, out);
}

/**
 * f(res) giving an average area or length, where f is chosen by the unit.
 * Averages do not have radians support.
 */
void tmplResToMeasure(sqlite3_context *context, sqlite3_value **argv,
                      const UnitSet *units, H3Error (*km)(int, double *),
                      H3Error (*m)(int, double *)) {
  assert(units->count == UNIT_COUNT_NO_RADS);
  int res;
  Unit unit;
  if (!argInt(context, argv[0], &res) ||
      !argUnit(context, argv[1], units, &unit)) {
    return;
  }
  double out;
  H3Error err = (unit == UNIT_KM ? km : m)(res, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_double(context, out);
}
