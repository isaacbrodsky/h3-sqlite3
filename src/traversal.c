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
