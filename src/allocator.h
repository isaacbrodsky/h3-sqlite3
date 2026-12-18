/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file allocator.h
 * @brief The memory functions that H3 is built to call.
 *
 * The H3 library is built to allocate memory through these, in place of
 * malloc and the rest, so that what it allocates counts against SQLite's
 * limits, and an allocation that SQLite cannot make fails in H3 too. Each is
 * defined in allocator.c.
 */

#ifndef H3EXT_ALLOCATOR_H
#define H3EXT_ALLOCATOR_H

#include <stddef.h>

void *h3ext_malloc(size_t size);
void *h3ext_calloc(size_t num, size_t size);
void *h3ext_realloc(void *ptr, size_t size);
void h3ext_free(void *ptr);

#endif
