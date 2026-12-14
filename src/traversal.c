/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file traversal.c
 * @brief SQL functions for grid traversal: distances, neighbors and local IJ
 * coordinates.
 */

#include "common.h"
#include "functions.h"
#include "tables.h"
#include <assert.h>

void sql_gridDistance(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &destination)) {
    return;
  }
  int64_t out;
  H3Error err = gridDistance(origin, destination, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int64(context, out);
}

void sql_areNeighborCells(sqlite3_context *context, int argc,
                          sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &destination)) {
    return;
  }
  int out;
  H3Error err = areNeighborCells(origin, destination, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, out);
}

/** Which local IJ coordinate to return. */
typedef enum { LOCAL_I, LOCAL_J } LocalCoordinate;

/** The I or the J coordinate of a cell, relative to an origin cell. */
static void tmplCellToLocalIOrJ(sqlite3_context *context, sqlite3_value **argv,
                                LocalCoordinate coordinate) {
  H3Index origin, index;
  if (!argIndex(context, argv[0], &origin) ||
      !argIndex(context, argv[1], &index)) {
    return;
  }
  CoordIJ ij;
  H3Error err = cellToLocalIj(origin, index, 0, &ij);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  sqlite3_result_int(context, coordinate == LOCAL_J ? ij.j : ij.i);
}

void sql_cellToLocalI(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 2);
  tmplCellToLocalIOrJ(context, argv, LOCAL_I);
}

void sql_cellToLocalJ(sqlite3_context *context, int argc,
                      sqlite3_value **argv) {
  assert(argc == 2);
  tmplCellToLocalIOrJ(context, argv, LOCAL_J);
}

void sql_localIjToCell(sqlite3_context *context, int argc,
                       sqlite3_value **argv) {
  assert(argc == 3);
  H3Index origin;
  CoordIJ ij;
  if (!argIndex(context, argv[0], &origin) ||
      !argInt(context, argv[1], &ij.i) || !argInt(context, argv[2], &ij.j)) {
    return;
  }
  H3Index out;
  H3Error err = localIjToCell(origin, &ij, 0, &out);
  if (err) {
    resultH3Error(context, err);
    return;
  }
  resultIndexLike(context, argv[0], out);
}

/*
 * Functions that give several rows
 */

/** f(origin, k) giving cells, with the most cells there can be from `size`. */
static void tmplGridCells(TableResult *result, sqlite3_value **argv,
                          H3Error (*size)(int, int64_t *),
                          H3Error (*function)(H3Index, int, H3Index *)) {
  H3Index origin;
  int k;
  if (!tableArgIndex(result, argv[0], &origin) ||
      !tableArgInt(result, argv[1], &k)) {
    return;
  }
  int64_t count;
  H3Error err = size(k, &count);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  H3Index *out = tableAllocate(result, count);
  if (!out) {
    return;
  }
  err = function(origin, k, out);
  if (err) {
    tableH3Error(result, err);
  }
}

void table_gridDisk(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  tmplGridCells(result, argv, maxGridDiskSize, gridDisk);
}

void table_gridRing(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  tmplGridCells(result, argv, maxGridRingSize, gridRing);
}

void table_gridDiskDistances(TableResult *result, int argc,
                             sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin;
  int k;
  if (!tableArgIndex(result, argv[0], &origin) ||
      !tableArgInt(result, argv[1], &k)) {
    return;
  }
  int64_t count;
  H3Error err = maxGridDiskSize(k, &count);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  // H3 gives the cells and the distances as two arrays. Twice the rows are
  // allocated, and the second half holds those arrays until they are copied
  // to the rows.
  H3Index *out = tableAllocate(result, 2 * count);
  if (!out) {
    return;
  }
  result->rows = count;
  H3Index *cells = out + 2 * count;
  int *distances = (int *)(cells + count);
  err = gridDiskDistances(origin, k, cells, distances);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  for (int64_t i = 0; i < count; i++) {
    out[2 * i] = cells[i];
    out[2 * i + 1] = (H3Index)distances[i];
  }
}

void table_gridPathCells(TableResult *result, int argc, sqlite3_value **argv) {
  assert(argc == 2);
  H3Index origin, destination;
  if (!tableArgIndex(result, argv[0], &origin) ||
      !tableArgIndex(result, argv[1], &destination)) {
    return;
  }
  int64_t size;
  H3Error err = gridPathCellsSize(origin, destination, &size);
  if (err) {
    tableH3Error(result, err);
    return;
  }
  H3Index *out = tableAllocate(result, size);
  if (!out) {
    return;
  }
  err = gridPathCells(origin, destination, out);
  if (err) {
    tableH3Error(result, err);
  }
}
