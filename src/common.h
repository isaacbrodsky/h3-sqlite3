/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file common.h
 * @brief Reading arguments and setting results, shared by the SQL functions.
 */

#ifndef H3EXT_COMMON_H
#define H3EXT_COMMON_H

#include "sqlite3ext.h"
#include <h3/h3api.h>

/* The SQLite API table, which is defined in h3ext.c. */
SQLITE_EXTENSION_INIT3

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
  INDEX_BAD_TYPE, /**< The value was a REAL or a BLOB */
  INDEX_NO_MEMORY /**< The value was TEXT that SQLite could not allocate */
} IndexStatus;

/** Which coordinate of a point to return. */
typedef enum { COORDINATE_LAT, COORDINATE_LNG } Coordinate;

/** The form in which an H3 index is returned. */
typedef enum { INDEX_AS_INTEGER, INDEX_AS_TEXT } IndexForm;

/** Units of measurement, in the order of `UnitSet.names`. */
typedef enum { UNIT_KM, UNIT_M, UNIT_RADS, UNIT_COUNT } Unit;

/** How many units there are without radians, which come last. */
#define UNIT_COUNT_NO_RADS UNIT_RADS

/** The units that a SQL function accepts. */
typedef struct {
  const char *names[UNIT_COUNT];    /**< Name of each unit, the first `count` */
  const char *altNames[UNIT_COUNT]; /**< Another accepted name, or NULL */
  int count;                        /**< How many units are accepted */
  const char *message;              /**< Error for any other unit */
} UnitSet;

/** Units of length, and of area. */
extern const UnitSet LENGTH_UNITS;
extern const UnitSet AREA_UNITS;

/** The same without radians, for functions H3 has no radians form of. */
extern const UnitSet LENGTH_UNITS_NO_RADS;
extern const UnitSet AREA_UNITS_NO_RADS;

/** Result of reading an argument from an SQL value. */
typedef enum {
  ARG_OK,   /**< The value was read */
  ARG_NULL, /**< The value was NULL */
  ARG_ERROR /**< The value cannot be used, and a message is set */
} ArgStatus;

/**
 * Shape of the geometry that a point or a boundary is written as. A point is
 * written from a boundary that has one vertex.
 */
typedef enum {
  GEOMETRY_POINT,
  GEOMETRY_LINESTRING,
  GEOMETRY_POLYGON
} GeometryType;

/** Format that a geometry is written in. The first two are text. */
typedef enum {
  FORMAT_WKT,
  FORMAT_GEOJSON,
  FORMAT_WKB,        /**< Well-known binary, as a BLOB */
  FORMAT_SPATIALITE, /**< SpatiaLite geometry BLOB, in SRID 4326 */
  FORMAT_GEOPACKAGE  /**< GeoPackage geometry BLOB, in SRS 4326 */
} GeometryFormat;

/* Each function is documented where it is defined, in common.c. */

/*
 * The H3 library is built to allocate memory through these, in place of
 * malloc and the rest, so that what it allocates counts against SQLite's
 * limits, and an allocation that SQLite cannot make fails in H3 too.
 */
void *h3ext_malloc(size_t size);
void *h3ext_calloc(size_t num, size_t size);
void *h3ext_realloc(void *ptr, size_t size);
void h3ext_free(void *ptr);

/** Error message for an H3 error, or for running out of memory. */
const char *h3ErrorMessage(H3Error err);

void resultError(sqlite3_context *context, const char *message);
void resultH3Error(sqlite3_context *context, H3Error err);
void resultIndex(sqlite3_context *context, H3Index index);
void resultIndexText(sqlite3_context *context, H3Index index);
void resultIndexAs(sqlite3_context *context, IndexForm form, H3Index index);
void resultIndexLike(sqlite3_context *context, sqlite3_value *like,
                     H3Index index);
int parseIndexText(const unsigned char *text, int length, H3Index *out);
IndexStatus indexFromValue(sqlite3_value *value, H3Index *out);
ArgStatus readIndex(sqlite3_value *value, H3Index *out, const char **message);
ArgStatus readInt(sqlite3_value *value, int *out, const char **message);
int argIndex(sqlite3_context *context, sqlite3_value *value, H3Index *out);
int argInt(sqlite3_context *context, sqlite3_value *value, int *out);
int argDouble(sqlite3_context *context, sqlite3_value *value, double *out);
int argInt64(sqlite3_context *context, sqlite3_value *value,
             sqlite3_int64 *out);
int argUnit(sqlite3_context *context, sqlite3_value *value,
            const UnitSet *units, Unit *out);
void resultBoundary(sqlite3_context *context, const CellBoundary *boundary,
                    GeometryType type, GeometryFormat format);
void resultPoint(sqlite3_context *context, const LatLng *point,
                 GeometryFormat format);
void tmplIndexToLatOrLng(sqlite3_context *context, sqlite3_value **argv,
                         H3Error (*function)(H3Index, LatLng *),
                         Coordinate coordinate);
void tmplIndexToIndex(sqlite3_context *context, sqlite3_value **argv,
                      H3Error (*function)(H3Index, H3Index *));
void tmplIndexIntToIndex(sqlite3_context *context, int argc,
                         sqlite3_value **argv,
                         H3Error (*function)(H3Index, int, H3Index *),
                         int inferOffset);
void tmplIndexToInt(sqlite3_context *context, sqlite3_value **argv,
                    int (*function)(H3Index));
void tmplIndexIsValid(sqlite3_context *context, sqlite3_value **argv,
                      int (*function)(H3Index));
void tmplIndexToPoint(sqlite3_context *context, sqlite3_value **argv,
                      H3Error (*function)(H3Index, LatLng *),
                      GeometryFormat format);
void tmplIndexToBoundary(sqlite3_context *context, sqlite3_value **argv,
                         H3Error (*function)(H3Index, CellBoundary *),
                         GeometryType type, GeometryFormat format);
void tmplIndexToMeasure(sqlite3_context *context, sqlite3_value **argv,
                        const UnitSet *units, H3Error (*km)(H3Index, double *),
                        H3Error (*m)(H3Index, double *),
                        H3Error (*rads)(H3Index, double *));
void tmplResToMeasure(sqlite3_context *context, sqlite3_value **argv,
                      const UnitSet *units, H3Error (*km)(int, double *),
                      H3Error (*m)(int, double *));

#endif
