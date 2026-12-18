/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file allocator.c
 * @brief The memory functions that H3 is built to call, which allocate from
 * SQLite.
 */

#include "allocator.h"
#include "sqlite3ext.h"
#include <stdint.h>
#include <string.h>

SQLITE_EXTENSION_INIT3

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
