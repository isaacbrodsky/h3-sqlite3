/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file h3_allocator.c
 * @brief The memory functions that H3 is built to call, for test programs that
 * link H3 without the extension.
 *
 * H3 is built to allocate through h3ext_malloc and the rest, which the
 * extension defines in src/allocator.c to allocate from SQLite. A program that
 * links H3 by itself, such as boundaries.c, links this file instead, which
 * allocates from the C library.
 */

#include <stdlib.h>

void *h3ext_malloc(size_t size) { return malloc(size); }

void *h3ext_calloc(size_t num, size_t size) { return calloc(num, size); }

void *h3ext_realloc(void *ptr, size_t size) { return realloc(ptr, size); }

void h3ext_free(void *ptr) { free(ptr); }
