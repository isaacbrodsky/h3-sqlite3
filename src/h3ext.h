/**
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file h3ext.h
 * @brief The entry point of the extension.
 */

#ifndef H3EXT_H
#define H3EXT_H

#include "sqlite3ext.h"

/*
 * The entry point is the only symbol the extension exports. The functions the
 * source files share with each other are hidden by the build.
 */
#ifdef _WIN32
#define H3EXT_EXPORT __declspec(dllexport)
#else
#define H3EXT_EXPORT __attribute__((visibility("default")))
#endif

/**
 * Registers the SQL functions with a database connection. SQLite finds this
 * function by its name when it loads the extension.
 */
H3EXT_EXPORT int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                                   const sqlite3_api_routines *pApi);

#endif
