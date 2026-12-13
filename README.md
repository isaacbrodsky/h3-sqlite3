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

The build formats the source with `clang-format` if it is installed. CI checks the formatting with the version pinned in `dev-requirements.txt`, which `pip install -r dev-requirements.txt` installs.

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

# Example

Install `sqlite3` on Debian like systems and run `sqlite3` from the build directory.

```sqlite
.load ./libh3ext
select printf('%x', h3_latlng_to_cell(37.7759, -122.4180, 9));
```

You should see `8928308280fffff` as the output.

# Conventions

* Latitude and longitude are in degrees, both as arguments and as results.
* H3 indexes are accepted as `INTEGER` or as hexadecimal `TEXT`, such as `'8928308280fffff'`.
* A function that is given an index and returns one returns it in the form it was given: `TEXT` for `TEXT`, and `INTEGER` for `INTEGER`. When there are two index arguments, the first decides. Text results are lower case, without leading zeros.
* Functions that create an index from other values, such as `h3_latlng_to_cell`, return `INTEGER`. Each has a variant with a `_string` suffix that returns `TEXT`.
* An `INTEGER` index never equals a `TEXT` one in SQLite, so store and compare indexes in one form. `h3_string_to_h3` and `h3_h3_to_string` convert between them.
* A function returns `NULL` if any of its arguments is `NULL`.
* H3 function calls that encounter an error will fail the query. This includes an argument of the wrong type. The error message starts with the function's name, for example `h3_latlng_to_cell: Resolution argument was outside of acceptable range`.
* As in H3 itself, most functions do not check that an index is valid first, and may return a meaningless result for one that is not. Use `h3_is_valid_cell` to check.

# Functions

Names follow the [H3 API](https://h3geo.org/docs/api/indexing), in snake case with an `h3_` prefix. `cell`, `edge` and `vertex` arguments are H3 indexes.

## Indexing

| Function | Returns |
| --- | --- |
| `h3_latlng_to_cell(lat, lng, res)` | The cell containing a point |
| `h3_latlng_to_cell_string(lat, lng, res)` | The same, as `TEXT` |
| `h3_cell_to_lat(cell)`, `h3_cell_to_lng(cell)` | The center of a cell |
| `h3_cell_to_boundary_wkt(cell)` | The outline of a cell as a WKT `POLYGON` |
| `h3_cell_to_boundary_geojson(cell)` | The outline of a cell as a GeoJSON `Polygon` |

## Inspection

| Function | Returns |
| --- | --- |
| `h3_get_resolution(cell)` | The resolution of an index, 0 to 15 |
| `h3_get_base_cell_number(cell)` | The base cell number of an index, 0 to 121 |
| `h3_get_index_digit(cell, res)` | The digit of an index at a resolution, 0 to 7 |
| `h3_construct_cell(res, base_cell, digit, ...)` | The cell with these components, given one digit for each resolution from 1 to `res` |
| `h3_construct_cell_string(res, base_cell, digit, ...)` | The same, as `TEXT` |
| `h3_string_to_h3(text)` | An index as an `INTEGER` |
| `h3_h3_to_string(index)` | An index as hexadecimal `TEXT` |
| `h3_is_valid_cell(cell)` | 1 if the value is a valid cell, otherwise 0 |
| `h3_is_valid_index(index)` | 1 if the value is a valid cell, directed edge or vertex, otherwise 0 |
| `h3_is_res_class_iii(cell)` | 1 if the cell's resolution has Class III orientation |
| `h3_is_pentagon(cell)` | 1 if the cell is a pentagon |
| `h3_max_face_count(cell)` | The most icosahedron faces the cell can intersect |

## Hierarchy

When `res` is left out, it is one resolution coarser than the cell for the parent, and one finer for children.

| Function | Returns |
| --- | --- |
| `h3_cell_to_parent(cell [, res])` | The ancestor of a cell at a coarser resolution |
| `h3_cell_to_center_child(cell [, res])` | The center descendant of a cell at a finer resolution |
| `h3_cell_to_children_size(cell [, res])` | How many descendants a cell has at a finer resolution |
| `h3_cell_to_child_pos(child, parent_res)` | The position of a cell among the descendants of its ancestor at `parent_res` |
| `h3_child_pos_to_cell(pos, parent, child_res)` | The descendant of `parent` at that position |

## Traversal

| Function | Returns |
| --- | --- |
| `h3_grid_distance(origin, destination)` | The distance between two cells, in cells |
| `h3_are_neighbor_cells(origin, destination)` | 1 if the cells share an edge |
| `h3_cell_to_local_i(origin, cell)`, `h3_cell_to_local_j(origin, cell)` | The local IJ coordinates of a cell, relative to an origin cell |
| `h3_local_ij_to_cell(origin, i, j)` | The cell at local IJ coordinates |

## Directed edges

| Function | Returns |
| --- | --- |
| `h3_cells_to_directed_edge(origin, destination)` | The directed edge between two neighboring cells |
| `h3_is_valid_directed_edge(edge)` | 1 if the value is a valid directed edge, otherwise 0 |
| `h3_get_directed_edge_origin(edge)` | The cell the edge starts from |
| `h3_get_directed_edge_destination(edge)` | The cell the edge leads to |
| `h3_reverse_directed_edge(edge)` | The edge in the opposite direction |
| `h3_directed_edge_to_boundary_wkt(edge)` | The edge as a WKT `LINESTRING` |
| `h3_directed_edge_to_boundary_geojson(edge)` | The edge as a GeoJSON `LineString` |

## Vertexes

| Function | Returns |
| --- | --- |
| `h3_cell_to_vertex(cell, vertex_num)` | A vertex of a cell, numbered from 0 |
| `h3_vertex_to_lat(vertex)`, `h3_vertex_to_lng(vertex)` | The location of a vertex |
| `h3_is_valid_vertex(vertex)` | 1 if the value is a valid vertex, otherwise 0 |

## Measurement

The `unit` argument is required. It is `'km'`, `'m'` or `'rads'` for a length, and `'km2'`, `'m2'` or `'rads2'` for an area. The averages do not have a radians form.

| Function | Returns |
| --- | --- |
| `h3_cell_area(cell, unit)` | The area of a cell |
| `h3_edge_length(edge, unit)` | The length of a directed edge |
| `h3_get_hexagon_area_avg(res, unit)` | The average area of a hexagon at a resolution |
| `h3_get_hexagon_edge_length_avg(res, unit)` | The average edge length of a hexagon at a resolution |
| `h3_great_circle_distance(lat1, lng1, lat2, lng2, unit)` | The distance between two points |

## Miscellaneous

| Function | Returns |
| --- | --- |
| `h3_get_num_cells(res)` | How many cells there are at a resolution |
| `h3_res0_cell_count()` | How many resolution 0 cells there are, 122 |
| `h3_pentagon_count()` | How many pentagons there are at each resolution, 12 |
| `h3_degs_to_rads(degrees)`, `h3_rads_to_degs(radians)` | An angle converted between degrees and radians |

## Geometry output

WKT and GeoJSON coordinates are in degrees, longitude first, and a polygon repeats its first point at the end. Coordinates are as H3 gives them: the outline of a cell that crosses the antimeridian is not split.

A GeoJSON result is treated as JSON by the SQLite JSON functions, so this gives a GeoJSON `Feature` with a geometry object rather than a string:

```sqlite
select json_object(
  'type', 'Feature',
  'geometry', h3_cell_to_boundary_geojson(cell),
  'properties', json_object('cell', h3_h3_to_string(cell)));
```

## Not yet available

Functions that return several rows, such as `gridDisk`, `cellToChildren`, `compactCells` and `polygonToCells`, are not available yet.

# TODO

* H3 functions that return several rows, as table-valued functions
* Support for [Spatialite](https://www.gaia-gis.it/fossil/libspatialite/index)

# License

Copyright 2022 Isaac Brodsky. Licensed under the [Apache 2 License](./LICENSE).

H3 Copyright 2016 Uber Technologies, Inc.

DGGRID Copyright 2015 Southern Oregon University.
