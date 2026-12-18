/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file tables.h
 * @brief Table-valued SQL functions, for the H3 functions that return several
 * values. Each one is used in the FROM clause and gives a row per value:
 *
 *     select cell from h3_grid_disk('8928308280fffff', 1);
 *
 * tables.c holds what they share and registers them. A function is
 * implemented by a `fill` function, which reads the arguments and stores all
 * of the rows in a TableResult. Each is in the source file of its group, next
 * to the scalar functions.
 *
 * They follow the conventions of the scalar functions that are listed in
 * common.h, and these:
 *
 * - A NULL argument gives no rows.
 * - Indexes are returned in the form of the first index argument.
 * - A set of cells is given as a JSON array of indexes, each an integer or a
 *   string of hexadecimal digits. The first of them counts as the first index
 *   argument.
 * - A polygon is given as a WKT `POLYGON` or a GeoJSON `Polygon`, to the
 *   function that is named for that format, with
 *   coordinates in degrees, longitude first.
 */

#ifndef H3EXT_TABLES_H
#define H3EXT_TABLES_H

#include "common.h"

/** The most result columns a table-valued function has. */
#define TABLE_MAX_COLUMNS 2
/** The most arguments a table-valued function has. */
#define TABLE_MAX_ARGS 3

/** The rows that a call of a table-valued function gives, or its error. */
typedef struct {
  /**
   * The values of the rows, `columns` for each row, allocated by
   * tableAllocate. An int result is stored as if it were an index.
   */
  H3Index *values;
  sqlite3_int64 rows; /**< Number of rows in `values` */
  int columns;        /**< Number of result columns of the function */
  /**
   * The form the indexes are returned in: that of the first index argument,
   * which tableArgIndex sets. If the function has no index argument, INTEGER,
   * or TEXT if its name has a `_string` suffix.
   */
  IndexForm form;
  int hasForm; /**< Whether an index argument has set `form` */
  sqlite3 *db; /**< The database connection the call is made on */
  /** Why the call failed, a string constant, or 0 if it has not */
  const char *error;
} TableResult;

/** A table-valued SQL function. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  /**
   * The CREATE TABLE statement that declares the columns: the result columns,
   * then one HIDDEN column for each argument.
   */
  const char *schema;
  int columns; /**< Number of result columns */
  /** How many of the result columns, counted from the first, are indexes */
  int indexColumns;
  int minArgs; /**< Number of arguments that are required */
  int maxArgs; /**< Number of arguments, including optional ones */
  /**
   * A row is left out when its first value is this. H3 marks the unused
   * entries of an array it fills with H3_NULL, or with -1 for an int.
   */
  H3Index unused;
  /** Reads the `argc` arguments that were given and stores the rows. */
  void (*fill)(TableResult *result, int argc, sqlite3_value **argv);
  /**
   * The form the indexes are returned in when no index argument decides it.
   * INTEGER default, TEXT for functions with `_string` suffix.
   */
  IndexForm form;
} TableFunction;

/* Each function is documented where it is defined, in tables.c. */

int registerTableFunctions(sqlite3 *db);
void tableError(TableResult *result, const char *message);
void tableH3Error(TableResult *result, H3Error err);
int tableArgIndex(TableResult *result, sqlite3_value *value, H3Index *out);
int tableArgInt(TableResult *result, sqlite3_value *value, int *out);
int tableArgIndexArray(TableResult *result, sqlite3_value *value, H3Index **out,
                       sqlite3_int64 *count);
H3Index *tableAllocate(TableResult *result, sqlite3_int64 rows);
void tmplIndexToIndexes(TableResult *result, sqlite3_value **argv, int count,
                        H3Error (*function)(H3Index, H3Index *));

/* Hierarchy */
void table_cellToChildren(TableResult *result, int argc, sqlite3_value **argv);
void table_compactCells(TableResult *result, int argc, sqlite3_value **argv);
void table_uncompactCells(TableResult *result, int argc, sqlite3_value **argv);

/* Traversal */
void table_gridDisk(TableResult *result, int argc, sqlite3_value **argv);
void table_gridDiskDistances(TableResult *result, int argc,
                             sqlite3_value **argv);
void table_gridRing(TableResult *result, int argc, sqlite3_value **argv);
void table_gridPathCells(TableResult *result, int argc, sqlite3_value **argv);

/* Inspection */
void table_getIcosahedronFaces(TableResult *result, int argc,
                               sqlite3_value **argv);

/* Directed edges */
void table_originToDirectedEdges(TableResult *result, int argc,
                                 sqlite3_value **argv);
void table_directedEdgeToCells(TableResult *result, int argc,
                               sqlite3_value **argv);

/* Vertexes */
void table_cellToVertexes(TableResult *result, int argc, sqlite3_value **argv);
void table_edgeToVertexes(TableResult *result, int argc, sqlite3_value **argv);

/* Miscellaneous */
void table_getRes0Cells(TableResult *result, int argc, sqlite3_value **argv);
void table_getPentagons(TableResult *result, int argc, sqlite3_value **argv);

/* Regions */
void table_polygonWktToCells(TableResult *result, int argc,
                             sqlite3_value **argv);
void table_polygonGeoJsonToCells(TableResult *result, int argc,
                                 sqlite3_value **argv);
void table_polygonWktToCellsExperimental(TableResult *result, int argc,
                                         sqlite3_value **argv);
void table_polygonGeoJsonToCellsExperimental(TableResult *result, int argc,
                                             sqlite3_value **argv);

#endif
