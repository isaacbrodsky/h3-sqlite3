/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file tables.c
 * @brief What the table-valued SQL functions share, and their registration.
 *
 * A table-valued function is an eponymous virtual table: a virtual table that
 * exists without CREATE VIRTUAL TABLE, under the name of its module. Its
 * arguments are HIDDEN columns, and SQLite turns `f(a, b)` in a FROM clause
 * into equality constraints on them. All of the functions use one module,
 * which is told which function it is for by the TableFunction it is registered
 * with.
 */

#include "tables.h"
#include <assert.h>
#include <limits.h>

/** Every table-valued SQL function in the extension. */
static const TableFunction tableFunctions[] = {
    // Hierarchy
    {"h3_cell_to_children", "CREATE TABLE x(cell, parent HIDDEN, res HIDDEN)",
     1, 1, 1, 2, H3_NULL, table_cellToChildren},
    {"h3_compact_cells", "CREATE TABLE x(cell, cells HIDDEN)", 1, 1, 1, 1,
     H3_NULL, table_compactCells},
    {"h3_uncompact_cells", "CREATE TABLE x(cell, cells HIDDEN, res HIDDEN)", 1,
     1, 2, 2, H3_NULL, table_uncompactCells},
    // Traversal
    {"h3_grid_disk", "CREATE TABLE x(cell, origin HIDDEN, k HIDDEN)", 1, 1, 2,
     2, H3_NULL, table_gridDisk},
    {"h3_grid_disk_distances",
     "CREATE TABLE x(cell, distance INTEGER, origin HIDDEN, k HIDDEN)", 2, 1, 2,
     2, H3_NULL, table_gridDiskDistances},
    {"h3_grid_ring", "CREATE TABLE x(cell, origin HIDDEN, k HIDDEN)", 1, 1, 2,
     2, H3_NULL, table_gridRing},
    {"h3_grid_path_cells",
     "CREATE TABLE x(cell, origin HIDDEN, destination HIDDEN)", 1, 1, 2, 2,
     H3_NULL, table_gridPathCells},
    // Regions
    {"h3_polygon_wkt_to_cells",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN)", 1, 1, 2, 2, H3_NULL,
     table_polygonWktToCells},
    {"h3_polygon_wkt_to_cells_string",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN)", 1, 1, 2, 2, H3_NULL,
     table_polygonWktToCells, INDEX_AS_TEXT},
    {"h3_polygon_wkt_to_cells_experimental",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN, containment HIDDEN)", 1,
     1, 2, 3, H3_NULL, table_polygonWktToCellsExperimental},
    {"h3_polygon_wkt_to_cells_experimental_string",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN, containment HIDDEN)", 1,
     1, 2, 3, H3_NULL, table_polygonWktToCellsExperimental, INDEX_AS_TEXT},
    {"h3_polygon_geojson_to_cells",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN)", 1, 1, 2, 2, H3_NULL,
     table_polygonGeoJsonToCells},
    {"h3_polygon_geojson_to_cells_string",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN)", 1, 1, 2, 2, H3_NULL,
     table_polygonGeoJsonToCells, INDEX_AS_TEXT},
    {"h3_polygon_geojson_to_cells_experimental",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN, containment HIDDEN)", 1,
     1, 2, 3, H3_NULL, table_polygonGeoJsonToCellsExperimental},
    {"h3_polygon_geojson_to_cells_experimental_string",
     "CREATE TABLE x(cell, polygon HIDDEN, res HIDDEN, containment HIDDEN)", 1,
     1, 2, 3, H3_NULL, table_polygonGeoJsonToCellsExperimental, INDEX_AS_TEXT},
    // Inspection
    {"h3_get_icosahedron_faces", "CREATE TABLE x(face INTEGER, cell HIDDEN)", 1,
     0, 1, 1, (H3Index)-1, table_getIcosahedronFaces},
    // Directed edges
    {"h3_origin_to_directed_edges", "CREATE TABLE x(edge, origin HIDDEN)", 1, 1,
     1, 1, H3_NULL, table_originToDirectedEdges},
    {"h3_directed_edge_to_cells", "CREATE TABLE x(cell, edge HIDDEN)", 1, 1, 1,
     1, H3_NULL, table_directedEdgeToCells},
    // Vertexes
    {"h3_cell_to_vertexes", "CREATE TABLE x(vertex, cell HIDDEN)", 1, 1, 1, 1,
     H3_NULL, table_cellToVertexes},
    {"h3_edge_to_vertexes", "CREATE TABLE x(vertex, edge HIDDEN)", 1, 1, 1, 1,
     H3_NULL, table_edgeToVertexes},
    // Miscellaneous
    {"h3_get_res0_cells", "CREATE TABLE x(cell)", 1, 1, 0, 0, H3_NULL,
     table_getRes0Cells},
    {"h3_get_res0_cells_string", "CREATE TABLE x(cell)", 1, 1, 0, 0, H3_NULL,
     table_getRes0Cells, INDEX_AS_TEXT},
    {"h3_get_pentagons", "CREATE TABLE x(cell, res HIDDEN)", 1, 1, 1, 1,
     H3_NULL, table_getPentagons},
    {"h3_get_pentagons_string", "CREATE TABLE x(cell, res HIDDEN)", 1, 1, 1, 1,
     H3_NULL, table_getPentagons, INDEX_AS_TEXT},
};

/** The virtual table of a table-valued function. */
typedef struct {
  sqlite3_vtab base; /**< What SQLite keeps for a virtual table, comes first */
  const TableFunction *function;
  sqlite3 *db; /**< The database connection the table belongs to */
} Table;

/** A scan of a table-valued function, which is one call of it. */
typedef struct {
  sqlite3_vtab_cursor base; /**< What SQLite keeps for a cursor, comes first */
  TableResult result;
  sqlite3_int64 row;                   /**< The row the scan is at */
  int argc;                            /**< Number of arguments given */
  sqlite3_value *argv[TABLE_MAX_ARGS]; /**< Copies of the arguments */
} TableCursor;

/*
 * For the fill functions
 */

/** Fail the call of a table-valued function with `message`. */
void tableError(TableResult *result, const char *message) {
  result->error = message;
}

/** Fail the call with the H3 library's description of `err`. */
void tableH3Error(TableResult *result, H3Error err) {
  tableError(result, describeH3Error(err));
}

/**
 * Read an H3 index argument.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `result`.
 */
int tableArgIndex(TableResult *result, sqlite3_value *value, H3Index *out) {
  const char *message;
  ArgStatus status = readIndex(value, out, &message);
  if (status == ARG_ERROR) {
    tableError(result, message);
  } else if (status == ARG_OK && !result->hasForm) {
    result->hasForm = 1;
    result->form = sqlite3_value_type(value) == SQLITE_TEXT ? INDEX_AS_TEXT
                                                            : INDEX_AS_INTEGER;
  }
  return status == ARG_OK;
}

/**
 * Read an integer argument, such as a resolution.
 *
 * @return 1 if `out` was set.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `result`.
 */
int tableArgInt(TableResult *result, sqlite3_value *value, int *out) {
  const char *message;
  ArgStatus status = readInt(value, out, &message);
  if (status == ARG_ERROR) {
    tableError(result, message);
  }
  return status == ARG_OK;
}

/**
 * Read an argument that is a set of H3 indexes, given as a JSON array. Each
 * element is an integer or a string of hexadecimal digits.
 *
 * JSON arguments are parsed inside a SQLite sub-statement.
 *
 * @return 1 if `out` was set to `count` indexes, which the caller frees with
 * sqlite3_free.
 * 0 if the argument was NULL and `out` was not set.
 * 0 if the argument was not valid, with an error set on `result`.
 */
int tableArgIndexArray(TableResult *result, sqlite3_value *value, H3Index **out,
                       sqlite3_int64 *count) {
  static const char *notAnArray = "expected a JSON array of H3 indexes";
  static const char *noMemory = "not enough memory for the JSON array";
  if (sqlite3_value_type(value) == SQLITE_NULL) {
    return 0;
  }
  sqlite3_stmt *statement;
  int rc = sqlite3_prepare_v2(
      result->db, "SELECT key, value FROM json_each(?1)", -1, &statement, 0);
  H3Index *indexes = 0;
  sqlite3_int64 used = 0, capacity = 0;
  const char *error = 0;
  if (rc != SQLITE_OK) {
    // Unless an allocation failed, which is checked for after the rows
    error = "the SQLite JSON functions are not available";
  } else {
    sqlite3_bind_value(statement, 1, value);
  }
  while (!error && (rc = sqlite3_step(statement)) == SQLITE_ROW) {
    if (used == capacity) {
      capacity = capacity ? capacity * 2 : 64;
      H3Index *grown = sqlite3_realloc64(indexes, (sqlite3_uint64)capacity *
                                                      sizeof(H3Index));
      if (!grown) {
        error = noMemory;
        break;
      }
      indexes = grown;
    }
    // The elements of an array have integer keys. The members of an object
    // have text keys, and any other JSON value is a row without a key.
    int isElement = sqlite3_column_type(statement, 0) == SQLITE_INTEGER;
    int type = sqlite3_column_type(statement, 1);
    if (!result->hasForm) {
      // The first index decides the form the indexes are returned in
      result->hasForm = 1;
      result->form = type == SQLITE_TEXT ? INDEX_AS_TEXT : INDEX_AS_INTEGER;
    }
    if (isElement && type == SQLITE_INTEGER) {
      indexes[used++] = (H3Index)sqlite3_column_int64(statement, 1);
    } else if (isElement && type == SQLITE_TEXT &&
               parseIndexText(sqlite3_column_text(statement, 1),
                              sqlite3_column_bytes(statement, 1),
                              &indexes[used])) {
      used++;
    } else {
      error = notAnArray;
    }
  }
  if (rc == SQLITE_NOMEM ||
      (error && sqlite3_errcode(result->db) == SQLITE_NOMEM)) {
    // Text that SQLite could not allocate looks like text that is not an index
    error = noMemory;
  } else if (!error && rc != SQLITE_DONE) {
    // The statement fails if the argument is not JSON
    error = notAnArray;
  }
  sqlite3_finalize(statement);
  if (error) {
    sqlite3_free(indexes);
    tableError(result, error);
    return 0;
  }
  *out = indexes;
  *count = used;
  return 1;
}

/**
 * Make room for `rows` rows, with every value set to 0. The table frees them.
 *
 * @return The values, `result->columns` for each row, or 0 if there is not
 * enough memory, in which case the error has been reported.
 */
H3Index *tableAllocate(TableResult *result, sqlite3_int64 rows) {
  assert(result->values == 0 && rows >= 0);
  sqlite3_int64 rowSize = (sqlite3_int64)sizeof(H3Index) * result->columns;
  // Check that the size will not overflow before allocating it
  if (rows < LLONG_MAX / rowSize) {
    // One row more, as an empty allocation would look like a failed one
    result->values = sqlite3_malloc64((sqlite3_uint64)((rows + 1) * rowSize));
  }
  if (!result->values) {
    tableError(result, "not enough memory for the rows");
    return 0;
  }
  for (sqlite3_int64 i = 0; i < rows * result->columns; i++) {
    result->values[i] = 0;
  }
  result->rows = rows;
  return result->values;
}

/** Body of a fill function: f(index) giving `count` indexes. */
void tmplIndexToIndexes(TableResult *result, sqlite3_value **argv, int count,
                        H3Error (*function)(H3Index, H3Index *)) {
  H3Index index;
  if (!tableArgIndex(result, argv[0], &index)) {
    return;
  }
  H3Index *out = tableAllocate(result, count);
  if (!out) {
    return;
  }
  H3Error err = function(index, out);
  if (err) {
    tableH3Error(result, err);
  }
}

/*
 * The virtual table module
 */

/** Free the rows and the arguments of a scan, ready for another call. */
static void tableCursorReset(TableCursor *cursor) {
  sqlite3_free(cursor->result.values);
  cursor->result = (TableResult){0};
  for (int i = 0; i < cursor->argc; i++) {
    sqlite3_value_free(cursor->argv[i]);
  }
  cursor->argc = 0;
  cursor->row = 0;
}

/** Move a scan forward to a row that is in use, if it is not at one. */
static void tableCursorSkipUnused(TableCursor *cursor) {
  const TableFunction *function = ((Table *)cursor->base.pVtab)->function;
  const TableResult *result = &cursor->result;
  while (cursor->row < result->rows &&
         result->values[cursor->row * result->columns] == function->unused) {
    cursor->row++;
  }
}

/** Create the virtual table of the function that `aux` points to. */
static int tableConnect(sqlite3 *db, void *aux, int argc,
                        const char *const *argv, sqlite3_vtab **vtab,
                        char **error) {
  (void)argc; /* Unused parameters */
  (void)argv;
  (void)error;
  const TableFunction *function = (const TableFunction *)aux;
  int rc = sqlite3_declare_vtab(db, function->schema);
  if (rc != SQLITE_OK) {
    return rc;
  }
  Table *table = sqlite3_malloc(sizeof(Table));
  if (!table) {
    return SQLITE_NOMEM;
  }
  *table = (Table){.function = function, .db = db};
  // Like the scalar functions, allow use in views and triggers
  sqlite3_vtab_config(db, SQLITE_VTAB_INNOCUOUS);
  *vtab = &table->base;
  return SQLITE_OK;
}

static int tableDisconnect(sqlite3_vtab *vtab) {
  sqlite3_free(vtab);
  return SQLITE_OK;
}

/**
 * SQLite's xBestIndex method, which it calls when it plans a query.
 *
 * SQLite turns each argument of a table function into a constraint that a
 * hidden column equals the argument's value. This finds those constraints and
 * asks SQLite to pass their values to tableFilter, in the order of the
 * arguments.
 *
 * @return SQLITE_OK if the function can be called. SQLITE_CONSTRAINT if an
 * argument is not available in the join order SQLite is trying. SQLITE_ERROR,
 * with a message, if there are too few arguments.
 */
static int tableBestIndex(sqlite3_vtab *vtab, sqlite3_index_info *info) {
  const TableFunction *function = ((Table *)vtab)->function;
  // For each argument, the constraint that gives it
  int constraints[TABLE_MAX_ARGS];
  for (int i = 0; i < TABLE_MAX_ARGS; i++) {
    constraints[i] = -1;
  }
  for (int i = 0; i < info->nConstraint; i++) {
    const struct sqlite3_index_constraint *constraint = &info->aConstraint[i];
    int arg = constraint->iColumn - function->columns;
    if (arg < 0 || constraint->op != SQLITE_INDEX_CONSTRAINT_EQ) {
      continue;
    }
    if (!constraint->usable) {
      // The argument comes from a table that is later in the join order
      // SQLite is trying, so that order cannot be used
      return SQLITE_CONSTRAINT;
    }
    constraints[arg] = i;
  }
  int argc = 0;
  while (argc < function->maxArgs && constraints[argc] >= 0) {
    info->aConstraintUsage[constraints[argc]].argvIndex = argc + 1;
    info->aConstraintUsage[constraints[argc]].omit = 1;
    argc++;
  }
  if (argc < function->minArgs) {
    sqlite3_free(vtab->zErrMsg);
    vtab->zErrMsg =
        sqlite3_mprintf("%s: expected %d %s", function->name, function->minArgs,
                        function->minArgs == 1 ? "argument" : "arguments");
    return SQLITE_ERROR;
  }
  info->estimatedCost = 100;
  info->estimatedRows = 100;
  return SQLITE_OK;
}

static int tableOpen(sqlite3_vtab *vtab, sqlite3_vtab_cursor **out) {
  (void)vtab; /* Unused parameter */
  TableCursor *cursor = sqlite3_malloc(sizeof(TableCursor));
  if (!cursor) {
    return SQLITE_NOMEM;
  }
  *cursor = (TableCursor){0};
  *out = &cursor->base;
  return SQLITE_OK;
}

static int tableClose(sqlite3_vtab_cursor *base) {
  tableCursorReset((TableCursor *)base);
  sqlite3_free(base);
  return SQLITE_OK;
}

/** Call the function with the arguments and keep the rows it gives. */
static int tableFilter(sqlite3_vtab_cursor *base, int idxNum,
                       const char *idxStr, int argc, sqlite3_value **argv) {
  (void)idxNum; /* Unused parameters */
  (void)idxStr;
  TableCursor *cursor = (TableCursor *)base;
  sqlite3_vtab *vtab = base->pVtab;
  const TableFunction *function = ((Table *)vtab)->function;
  tableCursorReset(cursor);
  // Kept because SQLite may read the hidden columns to check the constraints
  for (int i = 0; i < argc; i++) {
    cursor->argv[i] = sqlite3_value_dup(argv[i]);
    if (!cursor->argv[i]) {
      return SQLITE_NOMEM;
    }
    cursor->argc++;
  }
  TableResult *result = &cursor->result;
  result->columns = function->columns;
  result->form = function->form;
  result->db = ((Table *)vtab)->db;
  function->fill(result, argc, argv);
  if (result->error) {
    sqlite3_free(vtab->zErrMsg);
    vtab->zErrMsg = sqlite3_mprintf("%s: %s", function->name, result->error);
    // Leave the scan with no rows
    tableCursorReset(cursor);
    return SQLITE_ERROR;
  }
  tableCursorSkipUnused(cursor);
  return SQLITE_OK;
}

static int tableNext(sqlite3_vtab_cursor *base) {
  TableCursor *cursor = (TableCursor *)base;
  cursor->row++;
  tableCursorSkipUnused(cursor);
  return SQLITE_OK;
}

static int tableEof(sqlite3_vtab_cursor *base) {
  TableCursor *cursor = (TableCursor *)base;
  return cursor->row >= cursor->result.rows;
}

static int tableColumn(sqlite3_vtab_cursor *base, sqlite3_context *context,
                       int column) {
  TableCursor *cursor = (TableCursor *)base;
  const TableResult *result = &cursor->result;
  const TableFunction *function = ((Table *)base->pVtab)->function;
  if (column < result->columns) {
    H3Index value = result->values[cursor->row * result->columns + column];
    if (column < function->indexColumns) {
      resultIndexAs(context, result->form, value);
    } else {
      sqlite3_result_int64(context, (sqlite3_int64)value);
    }
  } else if (column - result->columns < cursor->argc) {
    sqlite3_result_value(context, cursor->argv[column - result->columns]);
  }
  // An optional argument that was not given is left as NULL
  return SQLITE_OK;
}

static int tableRowid(sqlite3_vtab_cursor *base, sqlite3_int64 *rowid) {
  *rowid = ((TableCursor *)base)->row;
  return SQLITE_OK;
}

/**
 * The module of every table-valued function. It has no xCreate, which is what
 * makes the tables eponymous, and no methods for writing.
 */
static const sqlite3_module tableModule = {
    .xConnect = tableConnect,
    .xBestIndex = tableBestIndex,
    .xDisconnect = tableDisconnect,
    .xOpen = tableOpen,
    .xClose = tableClose,
    .xFilter = tableFilter,
    .xNext = tableNext,
    .xEof = tableEof,
    .xColumn = tableColumn,
    .xRowid = tableRowid,
};

/** Register the table-valued functions with a database connection. */
int registerTableFunctions(sqlite3 *db) {
  int count = sizeof(tableFunctions) / sizeof(tableFunctions[0]);
  for (int i = 0; i < count; i++) {
    const TableFunction *function = &tableFunctions[i];
    assert(function->columns <= TABLE_MAX_COLUMNS &&
           function->maxArgs <= TABLE_MAX_ARGS);
    int rc = sqlite3_create_module(db, function->name, &tableModule,
                                   (void *)function);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  return SQLITE_OK;
}
