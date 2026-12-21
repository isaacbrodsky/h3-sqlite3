/*
 * h3-sqlite3
 * Copyright 2026 Isaac Brodsky
 */

/** @file arguments.h
 * @brief Decoding a fuzzer's input into the arguments of an SQL function.
 */

#ifndef H3EXT_FUZZER_ARGUMENTS_H
#define H3EXT_FUZZER_ARGUMENTS_H

#include <sqlite3.h>
#include <stddef.h>
#include <stdint.h>

/** Reads values from the input, giving 0 once it runs out. */
typedef struct {
  const uint8_t *data;
  size_t size;
} Reader;

/** Read one byte of the input, or 0 once it has run out. */
uint8_t readByte(Reader *reader);

/** Read 8 bytes of the input as a little-endian integer. */
uint64_t readUint64(Reader *reader);

/**
 * Bind one argument of a kind chosen by `kind`, with its value read from the
 * input.
 *
 * @return 0, or an SQLite error code if binding failed.
 */
int bindArgumentOfKind(sqlite3_stmt *statement, int position, uint8_t kind,
                       Reader *reader);

/**
 * Bind one argument read from the input. The first byte chooses the kind of
 * value, and the bytes after it its value.
 *
 * @return 0, or an SQLite error code if binding failed.
 */
int bindArgument(sqlite3_stmt *statement, int position, Reader *reader);

#endif
