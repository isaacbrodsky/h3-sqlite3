/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file oom.c
 * @brief Tests what the extension does when memory allocations fail.
 *
 * The extension allocates memory only through SQLite, so this program gives
 * SQLite an allocator that can be told to fail the Nth allocation from now.
 * Each thing under test is run with the 1st allocation failing, then the 2nd,
 * and so on, until it runs without reaching the allocation that would fail.
 * By then every allocation it makes has failed once.
 *
 * A run in which an allocation failed must either fail, or give the same
 * result as a run in which none did, as SQLite can recover from some failed
 * allocations of its own. If it fails with an error of the extension that the
 * statement does not usually give, the error must say that memory ran out.
 * Memory errors and leaks in those runs are for ASan and Valgrind to find,
 * which the tests can be run under.
 *
 * Usage: oom <path of the extension>
 */

#include <sqlite3.h>
#include <stdio.h>
#include <string.h>

/** A statement to run, and what it gives when no allocation fails. */
typedef struct {
  const char *sql;
  /** The values of every row, each followed by `|` */
  const char *expected;
  /** Text the error message contains, or 0 if the statement succeeds */
  const char *expectedError;
  /** Whether text is UTF-16 in the database, and so converted for a call */
  int utf16;
} OomCase;

static const OomCase oomCases[] = {
    // Scalar functions: an integer, a text and a geometry result
    {"select h3_cell_to_parent(617700169958293503, 8)", "613196570331971583|",
     0},
    {"select h3_cell_to_parent('8928308280fffff', 8)", "8828308281fffff|", 0},
    {"select length(h3_cell_to_boundary_wkt('8928308280fffff')) > 0", "1|", 0},
    {"select length(h3_cell_to_boundary_geojson('8928308280fffff')) > 0", "1|",
     0},
    {"select h3_cell_to_boundary_geojson('8928308280fffff') ->> 'type'",
     "Polygon|", 0},
    {"select length(h3_cell_to_boundary_wkb('8928308280fffff'))", "125|", 0},
    {"select length(h3_cell_to_boundary_spatialite('8928308280fffff'))", "164|",
     0},
    {"select length(h3_cell_to_boundary_gpkg('8928308280fffff'))", "165|", 0},
    {"select length(h3_cell_to_latlng_wkt('8928308280fffff')) > 0", "1|", 0},
    {"select h3_cell_to_latlng_geojson('8928308280fffff') ->> 'type'", "Point|",
     0},
    {"select length(h3_cell_to_latlng_gpkg('8928308280fffff'))", "29|", 0},
    // Scalar functions that fail
    {"select h3_cell_to_parent('zzz')", "", "h3_cell_to_parent: "},
    {"select h3_cell_to_parent('8928308280fffff', 10)", "",
     "h3_cell_to_parent: "},
    // Table-valued functions
    {"select count(*) from h3_grid_disk('8928308280fffff', 1)", "7|", 0},
    {"select count(*), min(distance), max(distance) "
     "from h3_grid_disk_distances(617700169958293503, 2)",
     "19|0|2|", 0},
    {"select count(*) from h3_grid_ring('8928308280fffff', 1)", "6|", 0},
    {"select count(*) from h3_cell_to_children('8928308280fffff', 10)", "7|",
     0},
    {"select cell from h3_grid_path_cells('8928308280fffff', "
     "'8928308280fffff')",
     "8928308280fffff|", 0},
    {"select origin, k from h3_grid_disk('8928308280fffff', 0)",
     "8928308280fffff|0|", 0},
    // A scan for each row of another table
    {"select count(*) from (select 0 as n union all select 1), "
     "h3_grid_disk('8928308280fffff', n)",
     "8|", 0},
    // Table-valued functions with the other ways of filling their rows
    {"select count(*) from h3_get_icosahedron_faces('8928308280fffff')", "1|",
     0},
    {"select count(*) from h3_origin_to_directed_edges('8928308280fffff')",
     "6|", 0},
    {"select count(*) from h3_get_res0_cells", "122|", 0},
    {"select count(*) from h3_get_pentagons(0)", "12|", 0},
    // Table-valued functions that take a JSON array, here one that is long
    // enough for the memory that the indexes are read into to grow
    {"select cell from h3_compact_cells((select json_group_array(cell) "
     "from h3_cell_to_children('8928308280fffff', 12)))",
     "8928308280fffff|", 0},
    {"select count(*) from h3_compact_cells("
     "json_array(617700169958293503, 617700169958031359))",
     "2|", 0},
    {"select count(*) from h3_uncompact_cells('[\"8928308280fffff\"]', 10)",
     "7|", 0},
    // Table-valued functions that take a polygon, as WKT and as GeoJSON with
    // a hole
    {"select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.42 37.77,"
     "-122.41 37.77,-122.41 37.78,-122.42 37.78,-122.42 37.77))', 9)",
     "10|", 0},
    {"select count(*) from h3_polygon_geojson_to_cells('{\"type\":\"Polygon\","
     "\"coordinates\":[[[-122.42,37.77],[-122.41,37.77],[-122.41,37.78],"
     "[-122.42,37.78],[-122.42,37.77]],[[-122.418,37.772],[-122.412,37.772],"
     "[-122.412,37.778],[-122.418,37.778],[-122.418,37.772]]]}', 9)",
     "8|", 0},
    {"select count(*) from h3_polygon_wkt_to_cells_experimental_string("
     "'POLYGON((-122.42 37.77,-122.41 37.77,-122.41 37.78,-122.42 37.78,"
     "-122.42 37.77))', 9, 'overlapping')",
     "18|", 0},
    // The same square with enough points along its sides for the memory they
    // are read into to grow. Each of 100 points is t of the way along a side.
    {"select count(*) from h3_polygon_geojson_to_cells((select "
     "json_object('type', 'Polygon', 'coordinates', json_array("
     "json_group_array(json_array("
     "-122.42 + 0.01 * (case side when 0 then t when 1 then 1 "
     "when 2 then 1 - t else 0 end), "
     "37.77 + 0.01 * (case side when 0 then 0 when 1 then t "
     "when 2 then 1 else 1 - t end))))) "
     "from (select key / 25 as side, (key % 25) / 25.0 as t "
     "from json_each('[' || substr(replace(hex(zeroblob(100)), '00', ',0'), 2) "
     "|| ']'))), 9)",
     "10|", 0},
    // Aggregate functions, the first with enough cells for the memory they are
    // kept in to grow
    {"select length(h3_cells_to_multi_polygon_wkt(cell)) > 0 "
     "from h3_grid_disk('8928308280fffff', 5)",
     "1|", 0},
    {"select h3_cells_to_multi_polygon_geojson(cell) ->> 'type' "
     "from h3_grid_disk(617700169958293503, 1)",
     "MultiPolygon|", 0},
    // Aggregate functions that fail
    {"select h3_cells_to_multi_polygon_wkt(cell) from (select "
     "'8928308280fffff' as cell union all select '8928308280fffff')",
     "", "h3_cells_to_multi_polygon_wkt: "},
    {"select h3_cells_to_multi_polygon_geojson('zzz')", "",
     "h3_cells_to_multi_polygon_geojson: "},
    // Table-valued functions that fail
    {"select * from h3_grid_disk('8928308280fffff')", "",
     "h3_grid_disk: expected 2 arguments"},
    {"select * from h3_grid_disk('zzz', 1)", "", "h3_grid_disk: "},
    {"select * from h3_grid_disk('8928308280fffff', -1)", "", "h3_grid_disk: "},
    {"select * from h3_compact_cells('[\"zzz\"]')", "", "h3_compact_cells: "},
    {"select * from h3_uncompact_cells('[\"8928308280fffff\"]', 8)", "",
     "h3_uncompact_cells: "},
    {"select * from h3_polygon_wkt_to_cells('POINT(0 0)', 9)", "",
     "h3_polygon_wkt_to_cells: "},
    {"select * from h3_polygon_geojson_to_cells('{\"type\":\"Point\"}', 9)", "",
     "h3_polygon_geojson_to_cells: "},
    // Text arguments that SQLite has to allocate a copy of
    {"select h3_cell_to_parent('8928308280fffff', 8)", "8828308281fffff|", 0,
     1},
    {"select h3_cell_area('8928308280fffff', 'km2') > 0", "1|", 0, 1},
    {"select h3_is_valid_cell('8928308280fffff')", "1|", 0, 1},
    {"select count(*) from h3_grid_disk('8928308280fffff', 1)", "7|", 0, 1},
    {"select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.42 37.77,"
     "-122.41 37.77,-122.41 37.78,-122.42 37.78,-122.42 37.77))', 9)",
     "10|", 0, 1},
    {"select count(*) from h3_polygon_wkt_to_cells_experimental("
     "'POLYGON((-122.42 37.77,-122.41 37.77,-122.41 37.78,-122.42 37.78,"
     "-122.42 37.77))', 9, 'full')",
     "2|", 0, 1},
};

/*
 * The allocator
 */

/** The allocator that SQLite would have used */
static sqlite3_mem_methods realMethods;
/** How many allocations from now the one that fails is, or 0 for none */
static int countdown = 0;
/** Whether an allocation has failed since the countdown was set */
static int injected = 0;

/** Count an allocation, and return whether it is the one to fail. */
static int shouldFail(void) {
  if (countdown > 0 && --countdown == 0) {
    injected = 1;
    return 1;
  }
  return 0;
}

static void *faultyMalloc(int size) {
  return shouldFail() ? 0 : realMethods.xMalloc(size);
}

static void *faultyRealloc(void *prior, int size) {
  // As with realloc, the prior allocation is still valid after a failure
  return shouldFail() ? 0 : realMethods.xRealloc(prior, size);
}

/** Fail the `n`th allocation from now. */
static void failAllocation(int n) {
  injected = 0;
  countdown = n;
}

/** Stop failing allocations, and return whether one failed. */
static int failedAllocation(void) {
  countdown = 0;
  return injected;
}

/*
 * Running the statements
 */

/** The values that a statement gave */
typedef struct {
  char text[1024];
  size_t length;
} Output;

/** Callback of sqlite3_exec that adds the values of a row to the output. */
static int collectRow(void *arg, int columns, char **values, char **names) {
  (void)names; /* Unused parameter */
  Output *output = (Output *)arg;
  for (int i = 0; i < columns; i++) {
    int written =
        snprintf(output->text + output->length,
                 sizeof(output->text) - output->length, "%s|",
                 // Also what a NULL is, and a value that could not be allocated
                 values[i] ? values[i] : "NULL");
    if (written < 0 ||
        (size_t)written >= sizeof(output->text) - output->length) {
      return 1;
    }
    output->length += (size_t)written;
  }
  return 0;
}

/** Whether a statement did what it does when no allocation fails. */
static int isExpected(sqlite3 *db, const OomCase *oomCase, int rc,
                      const Output *output) {
  if (oomCase->expectedError) {
    return rc == SQLITE_ERROR &&
           strstr(sqlite3_errmsg(db), oomCase->expectedError) != 0;
  }
  return rc == SQLITE_OK && strcmp(output->text, oomCase->expected) == 0;
}

/**
 * Whether the error of a statement that failed for want of memory is one that
 * the extension gave, as its errors start with the name of a function, and
 * blames something else.
 */
static int isWrongError(sqlite3 *db) {
  const char *message = sqlite3_errmsg(db);
  return strncmp(message, "h3_", 3) == 0 &&
         strstr(message, "not enough memory") == 0;
}

/**
 * Open a connection that has the extension loaded.
 *
 * @param utf16 Whether text is UTF-16 in the database, so that SQLite has to
 * allocate a copy of a text argument to give it to the extension as UTF-8.
 * @return The connection, or 0 after reporting what failed.
 */
static sqlite3 *openConnection(const char *extension, int utf16) {
  sqlite3 *db;
  char *error = 0;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK ||
      sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, 1, 0) !=
          SQLITE_OK ||
      sqlite3_load_extension(db, extension, 0, &error) != SQLITE_OK ||
      (utf16 && sqlite3_exec(db, "pragma encoding = 'UTF-16'", 0, 0, &error) !=
                    SQLITE_OK)) {
    printf("FAIL: could not open a database with %s: %s\n", extension,
           error ? error : sqlite3_errmsg(db));
    sqlite3_free(error);
    sqlite3_close(db);
    return 0;
  }
  return db;
}

/**
 * Run a statement with each of its allocations failing in turn.
 *
 * Each run has a new connection, so that it makes the same allocations as the
 * run before it up to the one that fails. A connection that a statement failed
 * on can be left needing more or fewer of them for the next statement.
 *
 * @return The number of failures.
 */
static int testStatement(const char *extension, const OomCase *oomCase) {
  int failures = 0;
  for (int n = 1;; n++) {
    sqlite3 *db = openConnection(extension, oomCase->utf16);
    if (!db) {
      return failures + 1;
    }
    Output output = {0};
    failAllocation(n);
    int rc = sqlite3_exec(db, oomCase->sql, collectRow, &output, 0);
    int failed = failedAllocation();
    int expected = isExpected(db, oomCase, rc, &output);
    if (failed && rc == SQLITE_OK && !expected) {
      failures++;
      printf("FAIL: %s\n  with allocation %d failing, got: %s\n", oomCase->sql,
             n, output.text);
    } else if (failed && !expected && isWrongError(db)) {
      failures++;
      printf("FAIL: %s\n  with allocation %d failing, got: %s\n", oomCase->sql,
             n, sqlite3_errmsg(db));
    } else if (!failed && !expected) {
      failures++;
      printf("FAIL: %s\n  got: %s (%s)\n", oomCase->sql, output.text,
             sqlite3_errmsg(db));
    }
    sqlite3_close(db);
    if (!failed) {
      // Every allocation has failed once, and this was the run with none
      printf("%s: %d allocations\n", oomCase->sql, n - 1);
      return failures;
    }
  }
}

/**
 * Load the extension into a new connection, with each of the allocations of
 * doing so failing in turn.
 *
 * @return The number of failures.
 */
static int testLoading(const char *extension) {
  int failures = 0;
  for (int n = 1;; n++) {
    sqlite3 *db;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) {
      printf("FAIL: could not open a database\n");
      sqlite3_close(db);
      return failures + 1;
    }
    sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION, 1, 0);
    failAllocation(n);
    int rc = sqlite3_load_extension(db, extension, 0, 0);
    int failed = failedAllocation();
    if (rc == SQLITE_OK) {
      // One of the functions of each kind that the extension registers last
      Output output = {0};
      rc = sqlite3_exec(db,
                        "select h3_rads_to_degs(0), count(*) "
                        "from h3_get_pentagons_string(0)",
                        collectRow, &output, 0);
      if (rc != SQLITE_OK || strcmp(output.text, "0.0|12|") != 0) {
        failures++;
        printf("FAIL: loading with allocation %d failing\n  got: %s (%s)\n", n,
               output.text, sqlite3_errmsg(db));
      }
    } else if (!failed) {
      failures++;
      printf("FAIL: loading the extension: %s\n", sqlite3_errmsg(db));
    }
    sqlite3_close(db);
    if (!failed) {
      printf("loading the extension: %d allocations\n", n - 1);
      return failures;
    }
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <path of the extension>\n", argv[0]);
    return 2;
  }
  const char *extension = argv[1];

  // Has to be done before SQLite is first used
  if (sqlite3_config(SQLITE_CONFIG_GETMALLOC, &realMethods) != SQLITE_OK) {
    fprintf(stderr, "Could not get the allocator of SQLite\n");
    return 2;
  }
  sqlite3_mem_methods faultyMethods = realMethods;
  faultyMethods.xMalloc = faultyMalloc;
  faultyMethods.xRealloc = faultyRealloc;
  if (sqlite3_config(SQLITE_CONFIG_MALLOC, &faultyMethods) != SQLITE_OK) {
    fprintf(stderr, "Could not set the allocator of SQLite\n");
    return 2;
  }
  // Without this a connection has memory of its own for small allocations,
  // which it then does not ask the allocator for
  if (sqlite3_config(SQLITE_CONFIG_LOOKASIDE, 0, 0) != SQLITE_OK) {
    fprintf(stderr, "Could not turn off the lookaside memory of SQLite\n");
    return 2;
  }

  // This connection keeps the extension loaded for the whole run
  sqlite3 *db = openConnection(extension, 0);
  if (!db) {
    return 2;
  }

  int failures = testLoading(extension);
  int count = sizeof(oomCases) / sizeof(oomCases[0]);
  for (int i = 0; i < count; i++) {
    failures += testStatement(extension, &oomCases[i]);
  }
  sqlite3_close(db);

  printf("%d failures\n", failures);
  return failures ? 1 : 0;
}
