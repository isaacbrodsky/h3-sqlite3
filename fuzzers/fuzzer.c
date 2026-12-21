/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file fuzzer.c
 * @brief Fuzzer for one SQL function of the extension.
 *
 * This file is compiled once for each SQL function, scalar or table-valued,
 * with FUZZ_FUNCTION defined to the function's name. The fuzzer works out how
 * the function is called from the database itself: the numbers of arguments
 * that a scalar function is registered with, or the hidden columns of a
 * table-valued one. Each input is decoded into a number of arguments and the
 * value of each, see `bindArgument`, and the function is called once with
 * them through a prepared statement. Every value of every row of the result
 * is read.
 *
 * The extension is linked into the fuzzer and registered as an automatic
 * extension, rather than loaded at run time, so that the sanitizers and the
 * fuzzer's coverage instrumentation see its code.
 *
 * Built with libFuzzer (ENABLE_LIBFUZZER), this is a libFuzzer target. Built
 * without it, it has a main function that runs the files named on its command
 * line as inputs, or, with no arguments, a fixed set of pseudo-random inputs.
 * That is how the tests run it.
 */

#include <h3/h3api.h>
#include <math.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FUZZ_FUNCTION
#error "FUZZ_FUNCTION must be defined to the name of an SQL function"
#endif

/* The entry point of the extension, in h3ext.c */
int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                      const sqlite3_api_routines *pApi);

/** The most arguments given to a function that takes any number of them. */
#define MAX_VARIADIC_ARGS 20
/** The most argument counts a scalar function is registered with. */
#define MAX_ARG_COUNTS 8
/** The most rows that an aggregate function is called on. */
#define MAX_AGGREGATE_ROWS 64
/** The most rows of a result that are read. */
#define MAX_ROWS 10000
/**
 * The most memory SQLite may hold. Allocations past it fail, as they would
 * when the system runs out, rather than taking the fuzzer's memory or time,
 * such as for a grid disk with a large k.
 */
#define HEAP_LIMIT (64 * 1024 * 1024)

/*
 * TODO: Remove this guard once H3 is fixed.
 *
 * When H3 cannot find a grid disk or ring the fast way, such as near a
 * pentagon, it falls back to an algorithm that is very slow: about 11 seconds
 * for a grid disk with k = 400, and about 10 times as long each time k
 * doubles. That is a problem in H3 that the extension does not work around,
 * and inputs that hit it time out, so the fuzzers for the functions that take
 * k skip inputs whose k is larger than this.
 */
#define GUARD_MAX_K 100
/** The position of the k argument of the functions that are guarded. */
#define GUARD_K_POSITION 2

/** Whether FUZZ_FUNCTION is guarded against a large k. */
static int isGuarded(void) {
  return strcmp(FUZZ_FUNCTION, "h3_grid_disk") == 0 ||
         strcmp(FUZZ_FUNCTION, "h3_grid_disk_distances") == 0 ||
         strcmp(FUZZ_FUNCTION, "h3_grid_ring") == 0;
}

/*
 * TODO: Remove this guard once H3 is fixed.
 *
 * H3's polygonToCells traces each edge of a polygon one cell at a time, so it
 * takes time in proportion to the length of the edges in cells, however few
 * cells are in the polygon. A thin polygon with long edges at a fine
 * resolution has a small size estimate, so the heap limit does not stop it:
 * one at resolution 12, with edges tens of degrees long, takes 6.5 seconds,
 * and each finer resolution is about 2.6 times as slow. That is a problem in
 * H3 that the extension does not work around, and inputs that hit it time
 * out, so the fuzzers for the functions that call polygonToCells skip inputs
 * whose polygon has edges longer in all than this many cells. The
 * experimental functions call another algorithm, and are not guarded.
 */
#define GUARD_MAX_EDGE_CELLS 100000
/** The positions of the polygon and resolution arguments that are guarded. */
#define GUARD_POLYGON_POSITION 1
#define GUARD_RES_POSITION 2

/** Whether FUZZ_FUNCTION is guarded against a polygon with long edges. */
static int isPolygonGuarded(void) {
  return strcmp(FUZZ_FUNCTION, "h3_polygon_wkt_to_cells") == 0 ||
         strcmp(FUZZ_FUNCTION, "h3_polygon_wkt_to_cells_string") == 0 ||
         strcmp(FUZZ_FUNCTION, "h3_polygon_geojson_to_cells") == 0 ||
         strcmp(FUZZ_FUNCTION, "h3_polygon_geojson_to_cells_string") == 0;
}

/** The database the function is called on, and how it is called. */
typedef struct {
  sqlite3 *db;
  int isTable;                   /**< Whether the function is table-valued */
  int isAggregate;               /**< Whether the function is an aggregate */
  int argCounts[MAX_ARG_COUNTS]; /**< Argument counts it can be called with */
  int argCountCount;             /**< Number of `argCounts` */
} Target;

/** Reads values from the input, giving 0 once it runs out. */
typedef struct {
  const uint8_t *data;
  size_t size;
} Reader;

static uint8_t readByte(Reader *reader) {
  if (reader->size == 0) {
    return 0;
  }
  uint8_t byte = reader->data[0];
  reader->data++;
  reader->size--;
  return byte;
}

static uint64_t readUint64(Reader *reader) {
  uint64_t value = 0;
  for (int i = 0; i < 8; i++) {
    value |= (uint64_t)readByte(reader) << (8 * i);
  }
  return value;
}

/* Fields of an H3 index: the bit each starts at, and its number of bits */
#define INDEX_HIGH_BIT 63
#define INDEX_MODE_OFFSET 59
#define INDEX_MODE_BITS 4
#define INDEX_RESERVED_OFFSET 56
#define INDEX_RESERVED_BITS 3
#define INDEX_RES_OFFSET 52
#define INDEX_BASE_CELL_OFFSET 45
#define INDEX_BASE_CELL_BITS 7
#define INDEX_DIGIT_BITS 3

/** Set the field of `index` at `offset` that has `bits` bits to `value`. */
static uint64_t setIndexField(uint64_t index, int offset, int bits,
                              uint64_t value) {
  uint64_t mask = ((1ULL << bits) - 1) << offset;
  return (index & ~mask) | ((value << offset) & mask);
}

/** The offset of digit `r` of an index, for resolution `r` from 1 to 15. */
static int digitOffset(int r) { return (15 - r) * INDEX_DIGIT_BITS; }

/**
 * An H3 index that is valid or nearly so: a cell, directed edge or vertex
 * with a valid resolution, base cell and digits, which a byte either leaves
 * alone or uses to break exactly one field of, with a value from the input.
 * Breaking one field reaches each check that an index is valid, which a
 * random 64 bit integer almost never gets past the first of. A second pass
 * can then flip any bits, to break several fields at once.
 */
static uint64_t readIndex(Reader *reader) {
  static const uint64_t modes[] = {1, 1, 2, 4};
  uint8_t kind = readByte(reader);
  uint64_t mode = modes[kind % 4];
  // A cell has no reserved bits, an edge has 1 to 6 and a vertex 0 to 5
  uint64_t reserved = mode == 2   ? 1 + kind / 4 % 6
                      : mode == 4 ? kind / 4 % 6
                                  : 0;
  int res = readByte(reader) % 16;
  uint64_t baseCell = readByte(reader) % 122;
  uint64_t index = (mode << INDEX_MODE_OFFSET) |
                   (reserved << INDEX_RESERVED_OFFSET) |
                   ((uint64_t)res << INDEX_RES_OFFSET) |
                   (baseCell << INDEX_BASE_CELL_OFFSET);
  for (int r = 1; r <= 15; r++) {
    // Digits after the resolution are 7, the ones up to it 0 to 6
    uint64_t digit = r <= res ? readByte(reader) % 7 : 7;
    index |= digit << digitOffset(r);
  }
  // In 3 cases of 8, and when the input has run out, the index is left as it
  // is
  uint8_t damage = readByte(reader);
  switch (damage % 8) {
  case 0:
  case 1:
  case 2:
    break;
  case 3: // The high bit, which must be 0
    index |= 1ULL << INDEX_HIGH_BIT;
    break;
  case 4: // Any mode, including ones that are not valid
    index = setIndexField(index, INDEX_MODE_OFFSET, INDEX_MODE_BITS,
                          readByte(reader));
    break;
  case 5: // Any reserved bits, such as a cell with them set
    index = setIndexField(index, INDEX_RESERVED_OFFSET, INDEX_RESERVED_BITS,
                          readByte(reader));
    break;
  case 6: // Any base cell, including 122 to 127
    index = setIndexField(index, INDEX_BASE_CELL_OFFSET, INDEX_BASE_CELL_BITS,
                          readByte(reader));
    break;
  default: // Any one digit: 7 up to the resolution, or not 7 after it
    index = setIndexField(index, digitOffset(1 + damage / 8 % 15),
                          INDEX_DIGIT_BITS, readByte(reader));
    break;
  }
  // A second pass, in 1 case of 4, flips any bits that the input chooses, so
  // that any combination of fields can be broken
  if (readByte(reader) % 4 == 3) {
    index ^= readUint64(reader);
  }
  return index;
}

/** Write `index` as hexadecimal text, the text form of an H3 index. */
static void indexText(uint64_t index, char *out, size_t size) {
  snprintf(out, size, "%llx", (unsigned long long)index);
}

/** Text for an argument that names a unit, or something close to one. */
static const char *const unitNames[] = {"km", "m", "rads", "km2", "m2", "rads2",
                                        "km^2", "m^2", "rads^2", "", "KM",
                                        "km ", "km^", "m^2 ",
                                        // The last one has an embedded NUL
                                        "m\0"};
/** Number of `unitNames`. */
#define UNIT_NAME_COUNT ((int)(sizeof(unitNames) / sizeof(unitNames[0])))

/** Text for an argument that says which cells are in a polygon. */
static const char *const containmentNames[] = {
    "center", "full",   "overlapping",     "overlapping_bbox",
    "",       "CENTER", "overlapping_bbo", "full "};
/** Number of `containmentNames`. */
#define CONTAINMENT_NAME_COUNT                                                 \
  ((int)(sizeof(containmentNames) / sizeof(containmentNames[0])))

/** The most rings of a generated polygon, and the most points of each. */
#define MAX_POLYGON_RINGS 4
#define MAX_RING_POINTS 16

/**
 * Append a polygon read from the input to `out`, as the text of a WKT
 * `POLYGON` or of a GeoJSON `Polygon`. Each ring is points around a center, at
 * a scale from the input, so that a polygon can be small enough for a fine
 * resolution or span the globe. A ring can have too few points, be closed or
 * not, and have coordinates out of range.
 */
static void appendPolygon(sqlite3_str *out, Reader *reader, int geoJson) {
  static const double scales[] = {1.0, 0.1, 0.01, 0.001};
  uint8_t shape = readByte(reader);
  int rings = 1 + shape % MAX_POLYGON_RINGS;
  double scale = scales[shape / MAX_POLYGON_RINGS % 4];
  int lowercase = shape & 0x40;
  if (geoJson) {
    sqlite3_str_appendall(out, "{\"type\":\"Polygon\",\"coordinates\":[");
  } else {
    sqlite3_str_appendall(out, lowercase ? "polygon (" : "POLYGON(");
  }
  for (int r = 0; r < rings; r++) {
    uint8_t ringShape = readByte(reader);
    int points = ringShape % (MAX_RING_POINTS + 1);
    int closed = ringShape & 0x80;
    // The center, in hundredths of a degree
    uint8_t low = readByte(reader);
    uint8_t high = readByte(reader);
    double lat = (int16_t)(low | (high << 8)) / 100.0;
    low = readByte(reader);
    high = readByte(reader);
    double lng = (int16_t)(low | (high << 8)) / 100.0;
    sqlite3_str_appendall(out, r ? "," : "");
    sqlite3_str_appendall(out, geoJson ? "[" : "(");
    double firstLat = lat, firstLng = lng;
    for (int i = 0; i < points + (closed && points ? 1 : 0); i++) {
      double pointLat = firstLat, pointLng = firstLng;
      if (i < points) {
        pointLat = lat + (int8_t)readByte(reader) * scale;
        pointLng = lng + (int8_t)readByte(reader) * scale;
        if (i == 0) {
          firstLat = pointLat;
          firstLng = pointLng;
        }
      }
      sqlite3_str_appendf(out, geoJson ? "%s[%.17g,%.17g]" : "%s%.17g %.17g",
                          i ? "," : "", pointLng, pointLat);
    }
    sqlite3_str_appendall(out, geoJson ? "]" : ")");
  }
  sqlite3_str_appendall(out, geoJson ? "]}" : ")");
}

/**
 * Bind one argument of a kind chosen by `kind`, with its value read from the
 * input.
 *
 * @return 0, or an SQLite error code if binding failed.
 */
static int bindArgumentOfKind(sqlite3_stmt *statement, int position,
                              uint8_t kind, Reader *reader) {
  switch (kind % 15) {
  case 0:
    return sqlite3_bind_null(statement, position);
  case 1: // Any 64 bit integer
    return sqlite3_bind_int64(statement, position,
                              (sqlite3_int64)readUint64(reader));
  case 2: // A small integer, such as a resolution, digit or k
    return sqlite3_bind_int64(statement, position, (int8_t)readByte(reader));
  case 3: { // Any double, including NaN and infinities
    uint64_t bits = readUint64(reader);
    double value;
    memcpy(&value, &bits, sizeof(value));
    return sqlite3_bind_double(statement, position, value);
  }
  case 4: { // A double in the range of coordinates in degrees
    // Read in separate statements, as C does not say in which order the
    // operands of | are evaluated
    uint8_t low = readByte(reader);
    uint8_t high = readByte(reader);
    int16_t raw = (int16_t)(low | (high << 8));
    return sqlite3_bind_double(statement, position, raw / 100.0);
  }
  case 5:   // Any text
  case 6: { // Any blob
    size_t length = readByte(reader);
    if (length > reader->size) {
      length = reader->size;
    }
    const void *bytes = reader->data;
    reader->data += length;
    reader->size -= length;
    if (kind % 15 == 5) {
      return sqlite3_bind_text(statement, position, (const char *)bytes,
                               (int)length, SQLITE_TRANSIENT);
    }
    return sqlite3_bind_blob(statement, position, bytes, (int)length,
                             SQLITE_TRANSIENT);
  }
  case 7: // An index as an integer
    return sqlite3_bind_int64(statement, position,
                              (sqlite3_int64)readIndex(reader));
  case 8: { // An index as text
    char text[17];
    indexText(readIndex(reader), text, sizeof(text));
    return sqlite3_bind_text(statement, position, text, -1, SQLITE_TRANSIENT);
  }
  case 9: { // A JSON array of indexes, as integers or text
    int count = readByte(reader) % 64;
    char json[64 * 24 + 3];
    size_t used = 0;
    json[used++] = '[';
    for (int i = 0; i < count; i++) {
      uint8_t form = readByte(reader);
      uint64_t index = readIndex(reader);
      const char *separator = i ? "," : "";
      if (form % 2) {
        used += (size_t)snprintf(json + used, sizeof(json) - used, "%s\"%llx\"",
                                 separator, (unsigned long long)index);
      } else {
        used += (size_t)snprintf(json + used, sizeof(json) - used, "%s%lld",
                                 separator, (long long)index);
      }
    }
    json[used++] = ']';
    json[used] = 0;
    return sqlite3_bind_text(statement, position, json, -1, SQLITE_TRANSIENT);
  }
  case 10: { // The name of a unit
    int choice = readByte(reader) % UNIT_NAME_COUNT;
    const char *name = unitNames[choice];
    int length = choice == UNIT_NAME_COUNT - 1 ? 2 : (int)strlen(name);
    return sqlite3_bind_text(statement, position, name, length,
                             SQLITE_TRANSIENT);
  }
  case 11:   // A WKT polygon
  case 12: { // A GeoJSON polygon
    sqlite3_str *text = sqlite3_str_new(0);
    appendPolygon(text, reader, kind % 15 == 12);
    int length = sqlite3_str_length(text);
    char *polygon = sqlite3_str_finish(text);
    if (!polygon) {
      return SQLITE_NOMEM;
    }
    // In 1 case of 4, cut the text short or change one byte of it, to reach
    // the errors for text that is nearly a polygon
    uint8_t damage = readByte(reader);
    if (damage % 4 == 3) {
      int at = (int)(readUint64(reader) % (uint64_t)length);
      if (damage & 0x80) {
        length = at;
      } else {
        polygon[at] = (char)readByte(reader);
      }
    }
    // The length is given, as a changed byte can be a NUL
    return sqlite3_bind_text(statement, position, polygon, length,
                             sqlite3_free);
  }
  case 13: { // The name of a containment mode
    const char *name =
        containmentNames[readByte(reader) % CONTAINMENT_NAME_COUNT];
    return sqlite3_bind_text(statement, position, name, -1, SQLITE_TRANSIENT);
  }
  default: // Zero-length blob, which is neither NULL nor text
    return sqlite3_bind_zeroblob(statement, position, readByte(reader) % 4);
  }
}

/**
 * Bind one argument read from the input. The first byte chooses the kind of
 * value, and the bytes after it its value.
 *
 * @return 0, or an SQLite error code if binding failed.
 */
static int bindArgument(sqlite3_stmt *statement, int position, Reader *reader) {
  uint8_t kind = readByte(reader);
  return bindArgumentOfKind(statement, position, kind, reader);
}

/** Read every value of a result row, so that each is converted and checked. */
static void readRow(sqlite3_stmt *statement) {
  int columns = sqlite3_column_count(statement);
  for (int i = 0; i < columns; i++) {
    switch (sqlite3_column_type(statement, i)) {
    case SQLITE_INTEGER:
      (void)sqlite3_column_int64(statement, i);
      break;
    case SQLITE_FLOAT:
      (void)sqlite3_column_double(statement, i);
      break;
    case SQLITE_TEXT:
    case SQLITE_BLOB: {
      const unsigned char *bytes =
          sqlite3_column_type(statement, i) == SQLITE_TEXT
              ? sqlite3_column_text(statement, i)
              : (const unsigned char *)sqlite3_column_blob(statement, i);
      int length = sqlite3_column_bytes(statement, i);
      // Touch every byte, so that a bad length is found
      volatile unsigned char sum = 0;
      for (int j = 0; bytes && j < length; j++) {
        sum += bytes[j];
      }
      (void)sum;
      break;
    }
    default:
      break;
    }
  }
}

/** Find out how FUZZ_FUNCTION is called, from the database. */
static void findTarget(Target *target) {
  sqlite3_stmt *statement;
  // A scalar or aggregate function is listed once for each number of
  // arguments
  if (sqlite3_prepare_v2(target->db,
                         "SELECT narg, type IN ('a', 'w') "
                         "FROM pragma_function_list "
                         "WHERE name = ?1 ORDER BY narg",
                         -1, &statement, 0) != SQLITE_OK) {
    fprintf(stderr, "listing functions failed: %s\n",
            sqlite3_errmsg(target->db));
    abort();
  }
  sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC);
  while (sqlite3_step(statement) == SQLITE_ROW &&
         target->argCountCount < MAX_ARG_COUNTS) {
    target->argCounts[target->argCountCount++] =
        sqlite3_column_int(statement, 0);
    target->isAggregate = sqlite3_column_int(statement, 1);
  }
  sqlite3_finalize(statement);
  if (target->argCountCount > 0) {
    return;
  }
  // A table-valued function takes one argument for each hidden column, and
  // can be given fewer, which it may refuse
  if (sqlite3_prepare_v2(target->db,
                         "SELECT count(*) FROM pragma_module_list m, "
                         "pragma_table_xinfo(m.name) c "
                         "WHERE m.name = ?1 AND c.hidden",
                         -1, &statement, 0) != SQLITE_OK ||
      (sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC),
       sqlite3_step(statement)) != SQLITE_ROW) {
    fprintf(stderr, "listing modules failed: %s\n", sqlite3_errmsg(target->db));
    abort();
  }
  int hidden = sqlite3_column_int(statement, 0);
  sqlite3_finalize(statement);
  // A count of 0 here is also a table with no arguments, so check it exists
  if (sqlite3_prepare_v2(target->db,
                         "SELECT 1 FROM pragma_module_list WHERE name = ?1", -1,
                         &statement, 0) != SQLITE_OK ||
      (sqlite3_bind_text(statement, 1, FUZZ_FUNCTION, -1, SQLITE_STATIC),
       sqlite3_step(statement)) != SQLITE_ROW) {
    fprintf(stderr, "%s is not a function of the extension\n", FUZZ_FUNCTION);
    abort();
  }
  sqlite3_finalize(statement);
  target->isTable = 1;
  for (int i = 0; i <= hidden; i++) {
    target->argCounts[target->argCountCount++] = i;
  }
}

/** Open the database and find the function, once. */
static Target *getTarget(void) {
  static Target target;
  if (target.db) {
    return &target;
  }
  // SQLite enforces the heap limit only while it counts the memory it uses,
  // which some builds of it do not do by default. This has to come before
  // anything initializes SQLite.
  if (sqlite3_config(SQLITE_CONFIG_MEMSTATUS, 1) != SQLITE_OK) {
    fprintf(stderr, "turning on SQLite's memory accounting failed\n");
    abort();
  }
  sqlite3_hard_heap_limit64(HEAP_LIMIT);
  if (sqlite3_hard_heap_limit64(-1) != HEAP_LIMIT) {
    fprintf(stderr, "setting SQLite's heap limit failed\n");
    abort();
  }
  if (sqlite3_auto_extension((void (*)(void))sqlite3_hext_init) != SQLITE_OK ||
      sqlite3_open(":memory:", &target.db) != SQLITE_OK) {
    fprintf(stderr, "opening the database failed\n");
    abort();
  }
  findTarget(&target);
  return &target;
}

/**
 * Whether the argument that `reader` is at, as bindArgument would bind it, is
 * a number larger than GUARD_MAX_K. Text that holds a number counts as that
 * number, as the functions accept it.
 */
static int isLargeK(sqlite3 *db, Reader reader) {
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(db, "SELECT abs(?1) > ?2", -1, &statement, 0) !=
      SQLITE_OK) {
    return 1;
  }
  sqlite3_bind_int(statement, 2, GUARD_MAX_K);
  // abs() fails for the smallest integer, which is large too
  int large = bindArgument(statement, 1, &reader) != SQLITE_OK ||
              sqlite3_step(statement) != SQLITE_ROW ||
              sqlite3_column_int(statement, 0);
  sqlite3_finalize(statement);
  return large;
}

/**
 * Whether the polygon and resolution arguments that `reader` is at, as
 * bindArgument would bind them, are a polygon whose edges are longer in all
 * than GUARD_MAX_EDGE_CELLS cells at that resolution. Each pair of numbers in
 * the text is taken to be a point, whatever the text is, so this counts the
 * edges between rings and of text that is not a polygon too, which only makes
 * it skip more.
 */
static int isLongPolygon(sqlite3 *db, Reader reader) {
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(db, "SELECT ?1, ?2", -1, &statement, 0) != SQLITE_OK) {
    return 1;
  }
  int isLong = 0;
  if (bindArgument(statement, 1, &reader) != SQLITE_OK ||
      bindArgument(statement, 2, &reader) != SQLITE_OK ||
      sqlite3_step(statement) != SQLITE_ROW) {
    isLong = 1;
  } else if (sqlite3_column_type(statement, 0) == SQLITE_TEXT &&
             sqlite3_value_numeric_type(sqlite3_column_value(statement, 1)) ==
                 SQLITE_INTEGER) {
    // The functions read text as a number, and a resolution that is not
    // valid fails before the polygon is traced
    sqlite3_int64 res = sqlite3_column_int64(statement, 1);
    double edgeKm;
    if (res >= INT32_MIN && res <= INT32_MAX &&
        getHexagonEdgeLengthAvgKm((int)res, &edgeKm) == E_SUCCESS) {
      const char *text = (const char *)sqlite3_column_text(statement, 0);
      double edgeRads = edgeKm / 6371.007180918475; // Earth's radius in km
      double cells = 0;
      double values[2];
      int count = 0;
      LatLng last = {0, 0};
      int points = 0;
      static const char *numberStart = "0123456789+-.";
      while (text && *text) {
        char *end = (char *)text;
        double value = 0;
        if (strchr(numberStart, *text)) {
          value = strtod(text, &end);
        }
        if (end == text) {
          text++;
          continue;
        }
        text = end;
        values[count++] = value;
        if (count == 2) {
          // Longitude first, in degrees
          LatLng point = {degsToRads(values[1]), degsToRads(values[0])};
          if (points++) {
            cells += greatCircleDistanceRads(&last, &point) / edgeRads;
          }
          last = point;
          count = 0;
        }
      }
      // H3 closes a ring that is left open, with an edge no longer than the
      // rest of the ring, so twice the points' path bounds what is traced.
      // Not a number, such as for a coordinate of 1e999, counts as long.
      isLong = !(2 * cells <= GUARD_MAX_EDGE_CELLS);
    }
  }
  sqlite3_finalize(statement);
  return isLong;
}

/**
 * Call an aggregate function with `argc` arguments on rows of them, read from
 * `reader`: SELECT f(column1, ...) FROM (VALUES (?, ...), ...). Each argument
 * keeps one kind of value from row to row, so that, for example, every row can
 * be a cell.
 */
static void fuzzAggregate(Target *target, int argc, Reader *reader) {
  int rows = 1 + readByte(reader) % MAX_AGGREGATE_ROWS;
  uint8_t kinds[MAX_VARIADIC_ARGS];
  for (int i = 0; i < argc; i++) {
    kinds[i] = readByte(reader);
  }
  sqlite3_str *sql = sqlite3_str_new(target->db);
  sqlite3_str_appendf(sql, "SELECT %s(", FUZZ_FUNCTION);
  for (int i = 0; i < argc; i++) {
    sqlite3_str_appendf(sql, "%scolumn%d", i ? ", " : "", i + 1);
  }
  sqlite3_str_appendall(sql, ") FROM (VALUES ");
  for (int row = 0; row < rows; row++) {
    sqlite3_str_appendall(sql, row ? ", (" : "(");
    for (int i = 0; i < argc; i++) {
      sqlite3_str_appendall(sql, i ? ", ?" : "?");
    }
    // A row of VALUES needs a column, even for a function with no arguments
    sqlite3_str_appendall(sql, argc ? ")" : "NULL)");
  }
  sqlite3_str_appendall(sql, ")");
  char *text = sqlite3_str_finish(sql);
  sqlite3_stmt *statement = 0;
  int rc = text ? sqlite3_prepare_v2(target->db, text, -1, &statement, 0)
                : SQLITE_NOMEM;
  sqlite3_free(text);
  if (rc != SQLITE_OK) {
    return;
  }
  for (int row = 0; row < rows; row++) {
    for (int i = 0; i < argc; i++) {
      if (bindArgumentOfKind(statement, row * argc + i + 1, kinds[i], reader) !=
          SQLITE_OK) {
        sqlite3_finalize(statement);
        return;
      }
    }
  }
  if (sqlite3_step(statement) == SQLITE_ROW) {
    readRow(statement);
  }
  sqlite3_finalize(statement);
}

/** Call the function with the arguments in `data`. */
static void fuzzOne(const uint8_t *data, size_t size) {
  Target *target = getTarget();
  Reader reader = {data, size};
  int argc = target->argCounts[readByte(&reader) % target->argCountCount];
  if (argc < 0) {
    argc = readByte(&reader) % (MAX_VARIADIC_ARGS + 1);
  }
  if (target->isAggregate) {
    fuzzAggregate(target, argc, &reader);
    return;
  }
  // SELECT f(?, ...), or SELECT rowid, * FROM f(?, ...)
  char sql[256];
  size_t used = (size_t)snprintf(sql, sizeof(sql),
                                 target->isTable ? "SELECT rowid, * FROM %s("
                                                 : "SELECT %s(",
                                 FUZZ_FUNCTION);
  for (int i = 0; i < argc; i++) {
    used += (size_t)snprintf(sql + used, sizeof(sql) - used, i ? ", ?" : "?");
  }
  snprintf(sql + used, sizeof(sql) - used, ")");
  sqlite3_stmt *statement;
  if (sqlite3_prepare_v2(target->db, sql, -1, &statement, 0) != SQLITE_OK) {
    // A table-valued function given too few arguments, or no memory
    return;
  }
  for (int i = 1; i <= argc; i++) {
    if ((i == GUARD_K_POSITION && isGuarded() &&
         isLargeK(target->db, reader)) ||
        (i == GUARD_POLYGON_POSITION && argc >= GUARD_RES_POSITION &&
         isPolygonGuarded() && isLongPolygon(target->db, reader)) ||
        bindArgument(statement, i, &reader) != SQLITE_OK) {
      sqlite3_finalize(statement);
      return;
    }
  }
  for (int rows = 0; rows < MAX_ROWS && sqlite3_step(statement) == SQLITE_ROW;
       rows++) {
    readRow(statement);
  }
  sqlite3_finalize(statement);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  fuzzOne(data, size);
  return 0;
}

#ifndef H3EXT_LIBFUZZER

/** Number of pseudo-random inputs run when no files are given. */
#define GENERATED_INPUTS 1000
/** The longest of those inputs. */
#define GENERATED_MAX_SIZE 256

/** Run a file as an input. @return 0 on success. */
static int runFile(const char *path) {
  FILE *file = fopen(path, "rb");
  if (!file) {
    fprintf(stderr, "cannot open %s\n", path);
    return 1;
  }
  uint8_t *data = 0;
  size_t size = 0, capacity = 0;
  for (;;) {
    if (size == capacity) {
      capacity = capacity ? capacity * 2 : 4096;
      uint8_t *grown = realloc(data, capacity);
      if (!grown) {
        free(data);
        fclose(file);
        fprintf(stderr, "out of memory reading %s\n", path);
        return 1;
      }
      data = grown;
    }
    size_t got = fread(data + size, 1, capacity - size, file);
    if (got == 0) {
      break;
    }
    size += got;
  }
  // fread gives 0 for an error as well as at the end of the file, such as
  // for a directory, which fopen can open
  if (ferror(file)) {
    free(data);
    fclose(file);
    fprintf(stderr, "cannot read %s\n", path);
    return 1;
  }
  fclose(file);
  fuzzOne(data, size);
  free(data);
  return 0;
}

int main(int argc, char **argv) {
  if (argc > 1) {
    int failed = 0;
    for (int i = 1; i < argc; i++) {
      failed |= runFile(argv[i]);
    }
    return failed;
  }
  // A fixed sequence, the same on every platform, from a xorshift generator
  uint64_t state = 0x9e3779b97f4a7c15ULL;
  uint8_t data[GENERATED_MAX_SIZE];
  for (int i = 0; i < GENERATED_INPUTS; i++) {
    size_t size = (size_t)i % (GENERATED_MAX_SIZE + 1);
    for (size_t j = 0; j < size; j++) {
      state ^= state << 13;
      state ^= state >> 7;
      state ^= state << 17;
      data[j] = (uint8_t)state;
    }
    fuzzOne(data, size);
  }
  Target *target = getTarget();
  sqlite3_close(target->db);
  printf("%s: ran %d inputs\n", FUZZ_FUNCTION, GENERATED_INPUTS);
  return 0;
}

#endif
