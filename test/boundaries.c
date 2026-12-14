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
 * the same index. They have to be the same to the last bit. It does so for
 * each binary format: WKB, SpatiaLite and GeoPackage.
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

/** Geometry type codes, which the binary formats share */
#define WKB_LINESTRING 2
#define WKB_POLYGON 3

/** The SRID of SpatiaLite and GeoPackage geometries */
#define SRID_WGS84 4326

/** The format of a binary boundary */
typedef enum { BINARY_WKB, BINARY_SPATIALITE, BINARY_GEOPACKAGE } BinaryFormat;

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
 * Compare a bounding box with a boundary from H3. Return 0 if it is the box
 * of the points, and otherwise a description of the difference.
 */
static const char *checkBoundingBox(const CellBoundary *boundary, double minLng,
                                    double minLat, double maxLng,
                                    double maxLat) {
  // The box has to reach every point, and a point has to be on each side
  int onMinLng = 0, onMinLat = 0, onMaxLng = 0, onMaxLat = 0;
  for (int i = 0; i < boundary->numVerts; i++) {
    double lng = radsToDegs(boundary->verts[i].lng);
    double lat = radsToDegs(boundary->verts[i].lat);
    if (lng < minLng || lng > maxLng || lat < minLat || lat > maxLat) {
      return "bounding box does not hold a point";
    }
    onMinLng |= lng == minLng;
    onMinLat |= lat == minLat;
    onMaxLng |= lng == maxLng;
    onMaxLat |= lat == maxLat;
  }
  if (!onMinLng || !onMinLat || !onMaxLng || !onMaxLat) {
    return "bounding box is larger than the points";
  }
  return 0;
}

/**
 * Read the header of a SpatiaLite geometry, up to its geometry type, and
 * compare it with a boundary from H3. The header is a start marker, the byte
 * order, the SRID, the bounding box of the points and an end marker. Return 0
 * if it is as expected, and otherwise a description of the first difference.
 */
static const char *checkSpatialiteHeader(Reader *reader,
                                         const CellBoundary *boundary) {
  if (readBits(reader, 1) != 0x00 || reader->overrun) {
    return "start marker";
  }
  uint64_t byteOrder = readBits(reader, 1);
  if (reader->overrun || byteOrder > 1) {
    return "byte order mark";
  }
  reader->littleEndian = (int)byteOrder;
  if (readBits(reader, 4) != SRID_WGS84) {
    return "SRID";
  }
  double minLng = readDouble(reader);
  double minLat = readDouble(reader);
  double maxLng = readDouble(reader);
  double maxLat = readDouble(reader);
  if (reader->overrun) {
    return "shorter than its bounding box";
  }
  const char *problem =
      checkBoundingBox(boundary, minLng, minLat, maxLng, maxLat);
  if (problem) {
    return problem;
  }
  if (readBits(reader, 1) != 0x7c) {
    return "end marker of the bounding box";
  }
  return 0;
}

/**
 * Read the header of a GeoPackage geometry, which the WKB follows, and
 * compare it with a boundary from H3. The header is the letters GP, a
 * version, a byte of flags, the SRS and a bounding box. The flags give the
 * byte order of the header, which values the bounding box has, and whether
 * the geometry is empty or of an extended type. Return 0 if the header is as
 * expected, and otherwise a description of the first difference.
 */
static const char *checkGeoPackageHeader(Reader *reader,
                                         const CellBoundary *boundary) {
  if (readBits(reader, 1) != 'G' || readBits(reader, 1) != 'P') {
    return "magic number";
  }
  if (readBits(reader, 1) != 0 || reader->overrun) {
    return "version";
  }
  uint64_t flags = readBits(reader, 1);
  reader->littleEndian = (int)(flags & 1);
  // The bounding box of X and Y only, which is what the points have
  if (((flags >> 1) & 7) != 1) {
    return "kind of bounding box";
  }
  if (flags >> 4) {
    return "flags for an empty or extended geometry";
  }
  if (readBits(reader, 4) != SRID_WGS84) {
    return "SRS";
  }
  double minLng = readDouble(reader);
  double maxLng = readDouble(reader);
  double minLat = readDouble(reader);
  double maxLat = readDouble(reader);
  if (reader->overrun) {
    return "shorter than its bounding box";
  }
  return checkBoundingBox(boundary, minLng, minLat, maxLng, maxLat);
}

/**
 * Compare a binary boundary with a boundary from H3. Return 0 if they are the
 * same, and otherwise a description of the first difference.
 */
static const char *checkBinary(const unsigned char *bytes, int length,
                               BinaryFormat format,
                               const CellBoundary *boundary, int polygon) {
  Reader reader = {.bytes = bytes, .length = length};
  if (format == BINARY_SPATIALITE) {
    const char *problem = checkSpatialiteHeader(&reader, boundary);
    if (problem) {
      return problem;
    }
  }
  if (format == BINARY_GEOPACKAGE) {
    const char *problem = checkGeoPackageHeader(&reader, boundary);
    if (problem) {
      return problem;
    }
  }
  // The WKB has a byte order of its own, also inside a GeoPackage geometry
  if (format != BINARY_SPATIALITE) {
    uint64_t byteOrder = readBits(&reader, 1);
    if (reader.overrun || byteOrder > 1) {
      return "byte order mark";
    }
    reader.littleEndian = (int)byteOrder;
  }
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
  if (format == BINARY_SPATIALITE && readBits(&reader, 1) != 0xfe) {
    return "end marker";
  }
  if (reader.overrun || reader.position != length) {
    return "bytes after the geometry";
  }
  return 0;
}

/**
 * Run a boundary function of the extension on an index and compare its result
 * with the boundary from H3.
 */
static void testBoundary(sqlite3 *db, const char *function, BinaryFormat format,
                         H3Index index, const CellBoundary *boundary,
                         int polygon) {
  char *sql = sqlite3_mprintf("select %s(?)", function);
  sqlite3_stmt *stmt = 0;
  const char *problem = "could not run the function";
  if (sql && sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK &&
      sqlite3_bind_int64(stmt, 1, (sqlite3_int64)index) == SQLITE_OK &&
      sqlite3_step(stmt) == SQLITE_ROW) {
    if (sqlite3_column_type(stmt, 0) != SQLITE_BLOB) {
      problem = "not a BLOB";
    } else {
      problem =
          checkBinary(sqlite3_column_blob(stmt, 0),
                      sqlite3_column_bytes(stmt, 0), format, boundary, polygon);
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
  testBoundary(db, "h3_cell_to_boundary_wkb", BINARY_WKB, cell, &boundary, 1);
  testBoundary(db, "h3_cell_to_boundary_spatialite", BINARY_SPATIALITE, cell,
               &boundary, 1);
  testBoundary(db, "h3_cell_to_boundary_gpkg", BINARY_GEOPACKAGE, cell,
               &boundary, 1);

  H3Index edges[6] = {0};
  if (originToDirectedEdges(cell, edges)) {
    failures++;
    printf("FAIL: H3 gave no edges for cell %llx\n", (unsigned long long)cell);
    return;
  }
  for (int i = 0; i < 6; i++) {
    // A pentagon has one edge fewer, and a 0 in its place
    if (edges[i] && !directedEdgeToBoundary(edges[i], &boundary)) {
      testBoundary(db, "h3_directed_edge_to_boundary_wkb", BINARY_WKB, edges[i],
                   &boundary, 0);
      testBoundary(db, "h3_directed_edge_to_boundary_spatialite",
                   BINARY_SPATIALITE, edges[i], &boundary, 0);
      testBoundary(db, "h3_directed_edge_to_boundary_gpkg", BINARY_GEOPACKAGE,
                   edges[i], &boundary, 0);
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
