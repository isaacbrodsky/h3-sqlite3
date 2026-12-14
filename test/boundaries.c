/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file boundaries.c
 * @brief Tests the binary boundaries against the H3 library.
 *
 * SQL cannot read a coordinate out of a BLOB, so the SQL tests only check the
 * structure of a binary boundary. This program reads every part of one, with
 * a reader that is written from the format and shares nothing with the writer
 * in the extension, and compares the points with the ones that H3 gives for
 * the same index. They have to be the same to the last bit.
 *
 * The indexes are the resolution 0 cells, a descendant of each at every finer
 * resolution, the pentagons of every resolution and the directed edges of all
 * of these.
 *
 * Usage: boundaries <path of the extension>
 */

#include <h3/h3api.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define RES0_CELLS 122
#define PENTAGONS 12
#define MAX_RES 15

/** WKB geometry type codes */
#define WKB_LINESTRING 2
#define WKB_POLYGON 3

/** How many indexes had a boundary that was not the expected one */
static int failures = 0;
/** How many boundaries were compared */
static int compared = 0;

/** A BLOB that is being read, and whether a read went past its end. */
typedef struct {
  const unsigned char *bytes;
  int length;
  int position;
  int littleEndian;
  int overrun;
} Reader;

/** Read an unsigned integer of `size` bytes in the byte order of the BLOB. */
static uint64_t readBits(Reader *reader, int size) {
  if (reader->position + size > reader->length) {
    reader->overrun = 1;
    return 0;
  }
  uint64_t bits = 0;
  for (int i = 0; i < size; i++) {
    int shift = reader->littleEndian ? i : size - 1 - i;
    bits |= (uint64_t)reader->bytes[reader->position + i] << (8 * shift);
  }
  reader->position += size;
  return bits;
}

static double readDouble(Reader *reader) {
  uint64_t bits = readBits(reader, 8);
  double value;
  memcpy(&value, &bits, sizeof(value));
  return value;
}

/**
 * Compare WKB with a boundary from H3. Return 0 if they are the same, and
 * otherwise a description of the first difference.
 */
static const char *checkWkb(const unsigned char *bytes, int length,
                            const CellBoundary *boundary, int polygon) {
  Reader reader = {.bytes = bytes, .length = length};
  uint64_t byteOrder = readBits(&reader, 1);
  if (reader.overrun || byteOrder > 1) {
    return "byte order mark";
  }
  reader.littleEndian = (int)byteOrder;
  if (readBits(&reader, 4) != (polygon ? WKB_POLYGON : WKB_LINESTRING)) {
    return "geometry type";
  }
  if (polygon && readBits(&reader, 4) != 1) {
    return "number of rings";
  }
  // A polygon repeats its first point to close the ring
  int count = boundary->numVerts + (polygon ? 1 : 0);
  if (readBits(&reader, 4) != (uint64_t)count) {
    return "number of points";
  }
  for (int i = 0; i < count; i++) {
    const LatLng *vert = &boundary->verts[i % boundary->numVerts];
    double lng = readDouble(&reader);
    double lat = readDouble(&reader);
    if (reader.overrun) {
      return "shorter than its points";
    }
    if (lng != radsToDegs(vert->lng) || lat != radsToDegs(vert->lat)) {
      return "coordinates of a point";
    }
  }
  if (reader.position != length) {
    return "bytes after the geometry";
  }
  return 0;
}

/**
 * Run a boundary function of the extension on an index and compare its result
 * with the boundary from H3.
 */
static void testBoundary(sqlite3 *db, const char *function, H3Index index,
                         const CellBoundary *boundary, int polygon) {
  char *sql = sqlite3_mprintf("select %s(?)", function);
  sqlite3_stmt *stmt = 0;
  const char *problem = "could not run the function";
  if (sql && sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK &&
      sqlite3_bind_int64(stmt, 1, (sqlite3_int64)index) == SQLITE_OK &&
      sqlite3_step(stmt) == SQLITE_ROW) {
    if (sqlite3_column_type(stmt, 0) != SQLITE_BLOB) {
      problem = "not a BLOB";
    } else {
      problem = checkWkb(sqlite3_column_blob(stmt, 0),
                         sqlite3_column_bytes(stmt, 0), boundary, polygon);
    }
  }
  sqlite3_finalize(stmt);
  sqlite3_free(sql);
  compared++;
  if (problem) {
    failures++;
    printf("FAIL: %s(%llx): %s\n", function, (unsigned long long)index,
           problem);
  }
}

/** Test the boundary of a cell, and of each directed edge from it. */
static void testCell(sqlite3 *db, H3Index cell) {
  CellBoundary boundary;
  if (cellToBoundary(cell, &boundary)) {
    failures++;
    printf("FAIL: H3 gave no boundary for cell %llx\n",
           (unsigned long long)cell);
    return;
  }
  testBoundary(db, "h3_cell_to_boundary_wkb", cell, &boundary, 1);

  H3Index edges[6] = {0};
  if (originToDirectedEdges(cell, edges)) {
    failures++;
    printf("FAIL: H3 gave no edges for cell %llx\n", (unsigned long long)cell);
    return;
  }
  for (int i = 0; i < 6; i++) {
    // A pentagon has one edge fewer, and a 0 in its place
    if (edges[i] && !directedEdgeToBoundary(edges[i], &boundary)) {
      testBoundary(db, "h3_directed_edge_to_boundary_wkb", edges[i], &boundary,
                   0);
    }
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <path of the extension>\n", argv[0]);
    return 2;
  }
  sqlite3 *db = 0;
  char *error = 0;
  if (sqlite3_open(":memory:", &db) != SQLITE_OK ||
      sqlite3_enable_load_extension(db, 1) != SQLITE_OK ||
      sqlite3_load_extension(db, argv[1], 0, &error) != SQLITE_OK) {
    fprintf(stderr, "Could not load the extension: %s\n",
            error ? error : sqlite3_errmsg(db));
    return 2;
  }

  H3Index res0Cells[RES0_CELLS];
  if (res0CellCount() != RES0_CELLS || getRes0Cells(res0Cells)) {
    fprintf(stderr, "Could not get the resolution 0 cells\n");
    return 2;
  }
  for (int res = 0; res <= MAX_RES; res++) {
    for (int i = 0; i < RES0_CELLS; i++) {
      H3Index cell;
      if (cellToCenterChild(res0Cells[i], res, &cell)) {
        fprintf(stderr, "Could not get a descendant cell\n");
        return 2;
      }
      testCell(db, cell);
    }
    // The pentagons of odd resolutions have 10 vertexes
    H3Index pentagons[PENTAGONS];
    if (pentagonCount() != PENTAGONS || getPentagons(res, pentagons)) {
      fprintf(stderr, "Could not get the pentagons\n");
      return 2;
    }
    for (int i = 0; i < PENTAGONS; i++) {
      testCell(db, pentagons[i]);
    }
  }
  sqlite3_close(db);

  printf("%d boundaries, %d failed\n", compared, failures);
  return failures ? 1 : 0;
}
