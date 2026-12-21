/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file fuzzer.c
 * @brief Fuzzer for one SQL function of the extension.
 *
 * This file is compiled once for each SQL function, scalar or table-valued,
 * with FUZZ_FUNCTION defined to the function's name. The fuzzer works out how
 * the function is called from the database itself: the numbers of arguments
 * that a scalar function is registered with, or the hidden columns of a
 * table-valued one. Each input is decoded into a number of arguments and the
 * value of each, see arguments.c, and the function is called once with
 * them through a prepared statement. Every value of every row of the result
 * is read.
 *
 * The extension is linked into the fuzzer and registered as an automatic
 * extension, rather than loaded at run time, so that the sanitizers and the
 * fuzzer's coverage instrumentation see its code.
 *
 * Built with libFuzzer (ENABLE_LIBFUZZER), this is a libFuzzer target. Built
 * without it, it has a main function that runs the files named on its command
 * line as inputs, or, with no arguments, a fixed set of pseudo-random inputs.
 * That is how the tests run it.
 */

#include "arguments.h"
#include "guards.h"

#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef FUZZ_FUNCTION
#error "FUZZ_FUNCTION must be defined to the name of an SQL function"
#endif

/* The entry point of the extension, in h3ext.c */
int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                      const sqlite3_api_routines *pApi);

/** The most arguments given to a function that takes any number of them. */
#define MAX_VARIADIC_ARGS 20
/**
 * The most argument counts a function can be called with: the numbers of
 * arguments a scalar or aggregate function is registered with, or 0 to the
 * number of hidden columns of a table-valued one. The fuzzer fails to start
 * for a function with more.
 */
#define MAX_ARG_COUNTS 8
/** The most rows that an aggregate function is called on. */
#define MAX_AGGREGATE_ROWS 64
/** The most rows of a result that are read. */
#define MAX_ROWS 10000
/**
 * The most memory SQLite may hold. Allocations past it fail, as they would
 * when the system runs out, rather than taking the fuzzer's memory or time,
 * such as for a grid disk with a large k.
 */
#define HEAP_LIMIT (64 * 1024 * 1024)

/** The database the function is called on, and how it is called. */
typedef struct {
  sqlite3 *db;
  int isTable;                   /**< Whether the function is table-valued */
  int isAggregate;               /**< Whether the function is an aggregate */
  int argCounts[MAX_ARG_COUNTS]; /**< Argument counts it can be called with */
  int argCountCount;             /**< Number of `argCounts` */
} Target;

/** Read every value of a result row, so that each is converted and checked. */
static void readRow(sqlite3_stmt *statement) {
  int columns = sqlite3_column_count(statement);
  for (int i = 0; i < columns; i++) {
    switch (sqlite3_column_type(statement, i)) {
    case SQLITE_INTEGER:
      (void)sqlite3_column_int64(statement, i);
      break;
    case SQLITE_FLOAT:
      (void)sqlite3_column_double(statement, i);
      break;
    case SQLITE_TEXT:
    case SQLITE_BLOB: {
      const unsigned char *bytes =
          sqlite3_column_type(statement, i) == SQLITE_TEXT
              ? sqlite3_column_text(statement, i)
              : (const unsigned char *)sqlite3_column_blob(statement, i);
      int length = sqlite3_column_bytes(statement, i);
      // Touch every byte, so that a bad length is found
      volatile unsigned char sum = 0;
      for (int j = 0; bytes && j < length; j++) {
        sum += bytes[j];
      }
      (void)sum;
      break;
    }
    default:
      break;
    }
  }
}

/** Find out how FUZZ_FUNCTION is called, from the database. */
static void findTarget(Target *target) {
  sqlite3_stmt *statement;
  // A scalar or aggregate function is listed once for each number of
  // arguments
  if (sqlite3_prepare_v2(target->db,
                         "SELECT narg, type IN ('a', 'w') "
                         "FROM pragma_function_list "
                         "WHERE name = ?1 ORDER BY narg",
                         -1, &statement, 0) != SQLITE_OK) {
    fprintf(stderr, "listing functions failed: %s\n",
            sqlite3_errmsg(target->db));
    abort();
  }
  sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC);
  while (sqlite3_step(statement) == SQLITE_ROW) {
    if (target->argCountCount == MAX_ARG_COUNTS) {
      fprintf(stderr, "%s has more than MAX_ARG_COUNTS argument counts\n",
              FUZZ_FUNCTION);
      abort();
    }
    target->argCounts[target->argCountCount++] =
        sqlite3_column_int(statement, 0);
    target->isAggregate = sqlite3_column_int(statement, 1);
  }
  sqlite3_finalize(statement);
  if (target->argCountCount > 0) {
    return;
  }
  // A table-valued function takes one argument for each hidden column, and
  // can be given fewer, which it may refuse
  if (sqlite3_prepare_v2(target->db,
                         "SELECT count(*) FROM pragma_module_list m, "
                         "pragma_table_xinfo(m.name) c "
                         "WHERE m.name = ?1 AND c.hidden",
                         -1, &statement, 0) != SQLITE_OK ||
      (sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC),
       sqlite3_step(statement)) != SQLITE_ROW) {
    fprintf(stderr, "listing modules failed: %s\n", sqlite3_errmsg(target->db));
    abort();
  }
  int hidden = sqlite3_column_int(statement, 0);
  sqlite3_finalize(statement);
  // A count of 0 here is also a table with no arguments, so check it exists
  if (sqlite3_prepare_v2(target->db,
                         "SELECT 1 FROM pragma_module_list WHERE name = ?1", -1,
                         &statement, 0) != SQLITE_OK ||
      (sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC),
       sqlite3_step(statement)) != SQLITE_ROW) {
    fprintf(stderr, "%s is not a function of the extension\n", FUZZ_FUNCTION);
    abort();
  }
  sqlite3_finalize(statement);
  target->isTable = 1;
  // It can be given 0 to `hidden` arguments
  if (hidden >= MAX_ARG_COUNTS) {
    fprintf(stderr, "%s has MAX_ARG_COUNTS or more hidden columns\n",
            FUZZ_FUNCTION);
    abort();
  }
  for (int i = 0; i <= hidden; i++) {
    target->argCounts[target->argCountCount++] = i;
  }
}

/** Open the database and find the function, once. */
static Target *getTarget(void) {
  static Target target;
  if (target.db) {
    return &target;
  }
  // SQLite enforces the heap limit only while it counts the memory it uses,
  // which some builds of it do not do by default. This has to come before
  // anything initializes SQLite.
  if (sqlite3_config(SQLITE_CONFIG_MEMSTATUS, 1) != SQLITE_OK) {
    fprintf(stderr, "turning on SQLite's memory accounting failed\n");
    abort();
  }
  sqlite3_hard_heap_limit64(HEAP_LIMIT);
  if (sqlite3_hard_heap_limit64(-1) != HEAP_LIMIT) {
    fprintf(stderr, "setting SQLite's heap limit failed\n");
    abort();
  }
  if (sqlite3_auto_extension((void (*)(void))sqlite3_hext_init) != SQLITE_OK ||
      sqlite3_open(":memory:", &target.db) != SQLITE_OK) {
    fprintf(stderr, "opening the database failed\n");
    abort();
  }
  findTarget(&target);
  return &target;
}

/**
 * Call an aggregate function with `argc` arguments on rows of them, read from
 * `reader`: SELECT f(column1, ...) FROM (VALUES (?, ...), ...). Each argument
 * keeps one kind of value from row to row, so that, for example, every row can
 * be a cell.
 */
static void fuzzAggregate(Target *target, int argc, Reader *reader) {
  int rows = 1 + readByte(reader) % MAX_AGGREGATE_ROWS;
  uint8_t kinds[MAX_VARIADIC_ARGS];
  for (int i = 0; i < argc; i++) {
    kinds[i] = readByte(reader);
  }
  sqlite3_str *sql = sqlite3_str_new(target->db);
  sqlite3_str_appendf(sql, "SELECT %s(", FUZZ_FUNCTION);
  for (int i = 0; i < argc; i++) {
    sqlite3_str_appendf(sql, "%scolumn%d", i ? ", " : "", i + 1);
  }
  sqlite3_str_appendall(sql, ") FROM (VALUES ");
  for (int row = 0; row < rows; row++) {
    sqlite3_str_appendall(sql, row ? ", (" : "(");
    for (int i = 0; i < argc; i++) {
      sqlite3_str_appendall(sql, i ? ", ?" : "?");
    }
    // A row of VALUES needs a column, even for a function with no arguments
    sqlite3_str_appendall(sql, argc ? ")" : "NULL)");
  }
  sqlite3_str_appendall(sql, ")");
  char *text = sqlite3_str_finish(sql);
  sqlite3_stmt *statement = 0;
  int rc = text ? sqlite3_prepare_v2(target->db, text, -1, &statement, 0)
                : SQLITE_NOMEM;
  sqlite3_free(text);
  if (rc != SQLITE_OK) {
    return;
  }
  for (int row = 0; row < rows; row++) {
    for (int i = 0; i < argc; i++) {
      if (bindArgumentOfKind(statement, row * argc + i + 1, kinds[i], reader) !=
          SQLITE_OK) {
        sqlite3_finalize(statement);
        return;
      }
    }
  }
  if (sqlite3_step(statement) == SQLITE_ROW) {
    readRow(statement);
  }
  sqlite3_finalize(statement);
}

/** Call the function with the arguments in `data`. */
static void fuzzOne(const uint8_t *data, size_t size) {
  Target *target = getTarget();
  Reader reader = {data, size};
  int argc = target->argCounts[readByte(&reader) % target->argCountCount];
  if (argc < 0) {
    argc = readByte(&reader) % (MAX_VARIADIC_ARGS + 1);
  }
  if (target->isAggregate) {
    fuzzAggregate(target, argc, &reader);
    return;
  }
  // SELECT f(?, ...), or SELECT rowid, * FROM f(?, ...)
  char sql[256];
  size_t used = (size_t)snprintf(sql, sizeof(sql),
                                 target->isTable ? "SELECT rowid, * FROM %s("
                                                 : "SELECT %s(",
                                 FUZZ_FUNCTION);
  for (int i = 0; i < argc; i++) {
    used += (size_t)snprintf(sql + used, sizeof(sql) - used, i ? ", ?" : "?");
  }
  snprintf(sql + used, sizeof(sql) - used, ")");
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(target->db, sql, -1, &statement, 0) != SQLITE_OK) {
    // A table-valued function given too few arguments, or no memory
    return;
  }
  for (int i = 1; i <= argc; i++) {
    if ((i == GUARD_K_POSITION && isKGuarded(FUZZ_FUNCTION) &&
         isLargeK(target->db, reader)) ||
        (i == GUARD_POLYGON_POSITION && argc >= GUARD_RES_POSITION &&
         isPolygonGuarded(FUZZ_FUNCTION) &&
         isLongPolygon(target->db, FUZZ_FUNCTION, reader)) ||
        bindArgument(statement, i, &reader) != SQLITE_OK) {
      sqlite3_finalize(statement);
      return;
    }
  }
  for (int rows = 0; rows < MAX_ROWS && sqlite3_step(statement) == SQLITE_ROW;
       rows++) {
    readRow(statement);
  }
  sqlite3_finalize(statement);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  fuzzOne(data, size);
  return 0;
}

#ifndef H3EXT_LIBFUZZER

/** Number of pseudo-random inputs run when no files are given. */
#define GENERATED_INPUTS 1000
/** The longest of those inputs. */
#define GENERATED_MAX_SIZE 256

/** Run a file as an input. @return 0 on success. */
static int runFile(const char *path) {
  FILE *file = fopen(path, "rb");
  if (!file) {
    fprintf(stderr, "cannot open %s\n", path);
    return 1;
  }
  uint8_t *data = 0;
  size_t size = 0, capacity = 0;
  for (;;) {
    if (size == capacity) {
      capacity = capacity ? capacity * 2 : 4096;
      uint8_t *grown = realloc(data, capacity);
      if (!grown) {
        free(data);
        fclose(file);
        fprintf(stderr, "out of memory reading %s\n", path);
        return 1;
      }
      data = grown;
    }
    size_t got = fread(data + size, 1, capacity - size, file);
    if (got == 0) {
      break;
    }
    size += got;
  }
  // fread gives 0 for an error as well as at the end of the file, such as
  // for a directory, which fopen can open
  if (ferror(file)) {
    free(data);
    fclose(file);
    fprintf(stderr, "cannot read %s\n", path);
    return 1;
  }
  fclose(file);
  fuzzOne(data, size);
  free(data);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1) {
    int failed = 0;
    for (int i = 1; i < argc; i++) {
      failed |= runFile(argv[i]);
    }
    return failed;
  }
  // A fixed sequence, the same on every platform, from a xorshift generator
  uint64_t state = 0x9e3779b97f4a7c15ULL;
  uint8_t data[GENERATED_MAX_SIZE];
  for (int i = 0; i < GENERATED_INPUTS; i++) {
    size_t size = (size_t)i % (GENERATED_MAX_SIZE + 1);
    for (size_t j = 0; j < size; j++) {
      state ^= state << 13;
      state ^= state >> 7;
      state ^= state << 17;
      data[j] = (uint8_t)state;
    }
    fuzzOne(data, size);
  }
  Target *target = getTarget();
  sqlite3_close(target->db);
  printf("%s: ran %d inputs\n", FUZZ_FUNCTION, GENERATED_INPUTS);
  return 0;
}

#endif
