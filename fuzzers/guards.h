/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file guards.h
 * @brief Inputs that the fuzzers skip, because H3 is too slow on them.
 *
 * TODO: Remove these guards once H3 is fixed. See guards.c.
 */

#ifndef H3EXT_FUZZER_GUARDS_H
#define H3EXT_FUZZER_GUARDS_H

#include "arguments.h"

/** The position of the k argument of the functions that are guarded. */
#define GUARD_K_POSITION 2
/** The positions of the polygon and resolution arguments that are guarded. */
#define GUARD_POLYGON_POSITION 1
#define GUARD_RES_POSITION 2

/** Whether the SQL function `name` is guarded against a large k. */
int isKGuarded(const char *name);

/** Whether the SQL function `name` is guarded against a polygon with long
 * edges. */
int isPolygonGuarded(const char *name);

/**
 * Whether the argument that `reader` is at, as bindArgument would bind it, is
 * a k too large for H3's slow grid disk algorithm.
 */
int isLargeK(sqlite3 *db, Reader reader);

/**
 * Whether the polygon and resolution arguments that `reader` is at, as
 * bindArgument would bind them for the function `name`, are a polygon with
 * edges too long for H3 to trace quickly.
 */
int isLongPolygon(sqlite3 *db, const char *name, Reader reader);

#endif
