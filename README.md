# h3-sqlite3

[![test-linux](https://github.com/isaacbrodsky/h3-sqlite3/workflows/test-linux/badge.svg)](https://github.com/isaacbrodsky/h3-sqlite3/actions)
[![codecov](https://codecov.io/gh/isaacbrodsky/h3-sqlite3/branch/master/graph/badge.svg)](https://codecov.io/gh/isaacbrodsky/h3-sqlite3)
[![H3 Version](https://img.shields.io/static/v1?label=h3&message=v4.6.0&color=blue)](https://github.com/uber/h3/releases/tag/v4.6.0)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)

h3-sqlite3 provides bindings for the [H3](https://github.com/uber/h3) library to [SQLite3](https://sqlite.org/).

# Compile

You need CMake, a C compiler, Git and the SQLite development headers (`libsqlite3-dev` on Debian like systems).

To compile:

```bash
mkdir build
cd build
cmake ..
make
```

This downloads H3 and builds it into the extension. To build from an H3 source directory you already have, add `-DH3_SOURCE_DIR=/path/to/h3` to the `cmake` command.

# Example

Install `sqlite3` on Debian like systems and run `sqlite3` from the build directory.

```sqlite
.load ./libh3ext
select printf('%x', h3_latlng_to_cell(37.7759, -122.4180, 9));
```

You should see `8928308280fffff` as the output.

# Conventions

* Latitude and longitude are in degrees, both as arguments and as results.
* H3 indexes are accepted as `INTEGER` or as hexadecimal `TEXT`, such as `'8928308280fffff'`, and are always returned as `INTEGER`. Use `h3_h3_to_string` to get the text form.
* A function returns `NULL` if any of its arguments is `NULL`.
* H3 function calls that encounter an error will fail the query. This includes an argument of the wrong type. The error message starts with the function's name, for example `h3_latlng_to_cell: Resolution argument was outside of acceptable range`.
* As in H3 itself, most functions do not check that an index is valid first, and may return a meaningless result for one that is not. Use `h3_is_valid_cell` to check.

# Implemented functions

* h3_latlng_to_cell
* h3_cell_to_lat
* h3_cell_to_lng
* h3_cell_to_parent
* h3_get_resolution
* h3_get_base_cell_number
* h3_string_to_h3
* h3_h3_to_string
* h3_is_valid_cell
* h3_is_res_class_iii
* h3_is_pentagon

# TODO

* All H3 functions supported
* Support for [Spatialite](https://www.gaia-gis.it/fossil/libspatialite/index)

# Test

Install `sqlite3` on Debian like systems, then in the build directory run:

```bash
ctest --output-on-failure
```

Tests are in [test](./test).

For a coverage report, which needs `gcc` and `lcov`:

```bash
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON ..
make coverage
```

To run the tests under a memory or undefined behavior checker, add one of these to the `cmake` command, then build and run `ctest` as usual:

* `-DENABLE_UBSAN=ON` builds the extension and H3 with UBSan.
* `-DENABLE_ASAN=ON` builds the extension and H3 with ASan. This needs `gcc` on Linux.
* `-DENABLE_VALGRIND=ON` runs `sqlite3` under Valgrind, which also checks for leaks.

The source should be formatted with `clang-format` 23.

# License

Copyright 2022, 2026 Isaac Brodsky. Licensed under the [Apache 2 License](./LICENSE).

H3 Copyright 2016 Uber Technologies, Inc.

DGGRID Copyright 2015 Southern Oregon University.
