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
 * Memory for the H3 library, which allocates through these functions.
 *
 * H3 takes a null pointer from an allocation for a failure, even for 0 bytes,
 * which C lets malloc give. It asks for 0 bytes for the loops of a set of
 * cells that covers the globe, which has none. SQLite gives a null pointer for
 * 0 bytes, so 0 is made 1. A realloc to 0 bytes would also free the memory in
 * SQLite, which H3 would then free again.
 *
 * The H3 functions that the extension calls never ask for a calloc that
 * overflows a size_t, so the tests cannot reach that path.
 */

/** The size to ask SQLite for, for `size` bytes. */
static sqlite3_uint64 allocationSize(size_t size) {
  return size ? (sqlite3_uint64)size : 1;
}

void *h3ext_malloc(size_t size) {
  return sqlite3_malloc64(allocationSize(size));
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

void *h3ext_realloc(void *ptr, size_t size) {
  return sqlite3_realloc64(ptr, allocationSize(size));
}

void h3ext_free(void *ptr) { sqlite3_free(ptr); }
