/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file arguments.c
 * @brief Decoding a fuzzer's input into the arguments of an SQL function.
 *
 * Each argument is a kind of value, chosen by a byte of the input, and the
 * value itself, read from the bytes after it. The kinds are those the
 * functions take, such as H3 indexes, arrays of them, polygons and unit names,
 * and values that are nearly those, to reach the checks that reject them.
 */

#include "arguments.h"

#include <stdio.h>
#include <string.h>

uint8_t readByte(Reader *reader) {
  if (reader->size == 0) {
    return 0;
  }
  uint8_t byte = reader->data[0];
  reader->data++;
  reader->size--;
  return byte;
}

uint64_t readUint64(Reader *reader) {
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
  // The next byte chooses which field to break, if any. For 3 of its 8
  // values, including the 0 read once the input has run out, the index is
  // left valid.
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
  // One time in 4, as the next byte chooses, a second pass flips any bits the
  // input chooses, so that several fields can be broken at once.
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

int bindArgumentOfKind(sqlite3_stmt *statement, int position, uint8_t kind,
                       Reader *reader) {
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
    // One time in 4, as the next byte chooses, cut the text short or change
    // one of its bytes, to reach the errors for text that is nearly a polygon.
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

int bindArgument(sqlite3_stmt *statement, int position, Reader *reader) {
  uint8_t kind = readByte(reader);
  return bindArgumentOfKind(statement, position, kind, reader);
}
