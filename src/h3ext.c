/**
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file h3ext.c
 * @brief Entry point of the extension, which registers the SQL functions.
 */

#include "h3ext.h"
#include "common.h"
#include "functions.h"

SQLITE_EXTENSION_INIT1

/** An SQL function provided by this extension. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  int argc;         /**< Number of arguments */
  void (*function)(sqlite3_context *, int, sqlite3_value **);
} H3ExtFunction;

/**
 * Every SQL function in the extension. A name appears more than once when the
 * function accepts different numbers of arguments.
 */
static const H3ExtFunction h3extFunctions[] = {
    {"h3_latlng_to_cell", 3, sql_latLngToCell},
    {"h3_cell_to_lat", 1, sql_cellToLat},
    {"h3_cell_to_lng", 1, sql_cellToLng},
    {"h3_cell_to_parent", 1, sql_cellToParent},
    {"h3_cell_to_parent", 2, sql_cellToParent},
    {"h3_get_resolution", 1, sql_getResolution},
    {"h3_get_base_cell_number", 1, sql_getBaseCellNumber},
    {"h3_string_to_h3", 1, sql_stringToH3},
    {"h3_h3_to_string", 1, sql_h3ToString},
    {"h3_is_valid_cell", 1, sql_isValidCell},
    {"h3_is_res_class_iii", 1, sql_isResClassIII},
    {"h3_is_pentagon", 1, sql_isPentagon},
};

/*
 * The entry point is the only symbol the extension exports. The functions the
 * source files share with each other are hidden by the build.
 */
#ifdef _WIN32
#define H3EXT_EXPORT __declspec(dllexport)
#else
#define H3EXT_EXPORT __attribute__((visibility("default")))
#endif

H3EXT_EXPORT int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                                   const sqlite3_api_routines *pApi) {
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg; /* Unused parameter */
  int count = sizeof(h3extFunctions) / sizeof(h3extFunctions[0]);
  for (int i = 0; i < count; i++) {
    const H3ExtFunction *f = &h3extFunctions[i];
    int rc = sqlite3_create_function(db, f->name, f->argc,
                                     SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                         SQLITE_DETERMINISTIC,
                                     (void *)f->name, f->function, 0, 0);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  return SQLITE_OK;
}
