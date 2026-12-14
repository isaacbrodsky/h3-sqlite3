# h3-sqlite3

[![test-linux](https://github.com/isaacbrodsky/h3-sqlite3/workflows/test-linux/badge.svg)](https://github.com/isaacbrodsky/h3-sqlite3/actions)
[![codecov](https://codecov.io/gh/isaacbrodsky/h3-sqlite3/branch/master/graph/badge.svg)](https://codecov.io/gh/isaacbrodsky/h3-sqlite3)
[![H3 Version](https://img.shields.io/static/v1?label=h3&message=v4.6.0&color=blue)](https://github.com/uber/h3/releases/tag/v4.6.0)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://github.com/isaacbrodsky/h3-sqlite3/blob/master/LICENSE)

[h3-sqlite3](https://github.com/isaacbrodsky/h3-sqlite3) provides bindings for the [H3](https://github.com/uber/h3) library to [SQLite3](https://sqlite.org/).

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

The [quick start](docs/quick-start.md) has some more first queries.

# Functions

Names follow the [H3 API](https://h3geo.org/docs/api/indexing), in snake case with an `h3_` prefix. `cell`, `edge` and `vertex` arguments are H3 indexes.

## Indexing

Each function is described in the [indexing reference](docs/api/indexing.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_latlng_to_cell(lat, lng, res)` | The cell containing a point |
| `h3_latlng_to_cell_string(lat, lng, res)` | The cell containing a point, as `TEXT` |
| `h3_cell_to_lat(cell)`, `h3_cell_to_lng(cell)` | The center of a cell |
| `h3_cell_to_latlng_wkt(cell)` | The center of a cell as a WKT `POINT` |
| `h3_cell_to_latlng_geojson(cell)` | The center of a cell as a GeoJSON `Point` |
| `h3_cell_to_latlng_wkb(cell)` | The center of a cell as a WKB `POINT`, a `BLOB` |
| `h3_cell_to_latlng_spatialite(cell)` | The center of a cell as a SpatiaLite `POINT` geometry |
| `h3_cell_to_latlng_gpkg(cell)` | The center of a cell as a GeoPackage `POINT` geometry |
| `h3_cell_to_boundary_wkt(cell)` | The outline of a cell as a WKT `POLYGON` |
| `h3_cell_to_boundary_geojson(cell)` | The outline of a cell as a GeoJSON `Polygon` |
| `h3_cell_to_boundary_wkb(cell)` | The outline of a cell as a WKB `POLYGON`, a `BLOB` |
| `h3_cell_to_boundary_spatialite(cell)` | The outline of a cell as a SpatiaLite `POLYGON` geometry |
| `h3_cell_to_boundary_gpkg(cell)` | The outline of a cell as a GeoPackage `POLYGON` geometry |

## Inspection

Each function is described in the [inspection reference](docs/api/inspection.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_get_resolution(cell)` | The resolution of an index, 0 to 15 |
| `h3_get_base_cell_number(cell)` | The base cell number of an index, 0 to 121 |
| `h3_get_index_digit(cell, res)` | The digit of an index at a resolution, 0 to 7 |
| `h3_construct_cell(res, base_cell, digit, ...)` | The cell with these components, given one digit for each resolution from 1 to `res` |
| `h3_construct_cell_string(res, base_cell, digit, ...)` | The cell with these components, given one digit for each resolution from 1 to `res`, as `TEXT` |
| `h3_string_to_h3(text)` | An index as an `INTEGER` |
| `h3_h3_to_string(index)` | An index as hexadecimal `TEXT` |
| `h3_is_valid_cell(cell)` | 1 if the value is a valid cell, otherwise 0 |
| `h3_is_valid_index(index)` | 1 if the value is a valid cell, directed edge or vertex, otherwise 0 |
| `h3_is_res_class_iii(cell)` | 1 if the cell's resolution has Class III orientation |
| `h3_is_pentagon(cell)` | 1 if the cell is a pentagon |
| `h3_max_face_count(cell)` | The most icosahedron faces the cell can intersect |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_get_icosahedron_faces(cell)` | `face` | Each icosahedron face the cell intersects, 0 to 19 |

## Hierarchy

Each function is described in the [hierarchy reference](docs/api/hierarchy.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_cell_to_parent(cell [, res])` | The ancestor of a cell at a coarser resolution |
| `h3_cell_to_center_child(cell [, res])` | The center descendant of a cell at a finer resolution |
| `h3_cell_to_children_size(cell [, res])` | How many descendants a cell has at a finer resolution |
| `h3_cell_to_child_pos(child, parent_res)` | The position of a cell among the descendants of its ancestor at `parent_res` |
| `h3_child_pos_to_cell(pos, parent, child_res)` | The descendant of `parent` at that position |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_cell_to_children(cell [, res])` | `cell` | Each descendant of a cell at a finer resolution |
| `h3_compact_cells(cells)` | `cell` | Each cell of the smallest set that covers the same area as a set of cells of one resolution |
| `h3_uncompact_cells(cells, res)` | `cell` | Each cell at a resolution that a set of cells covers |

## Traversal

Each function is described in the [traversal reference](docs/api/traversal.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_grid_distance(origin, destination)` | The distance between two cells, in cells |
| `h3_are_neighbor_cells(origin, destination)` | 1 if the cells share an edge |
| `h3_cell_to_local_i(origin, cell)`, `h3_cell_to_local_j(origin, cell)` | The local IJ coordinates of a cell, relative to an origin cell |
| `h3_local_ij_to_cell(origin, i, j)` | The cell at local IJ coordinates |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_grid_disk(origin, k)` | `cell` | Each cell within `k` cells of the origin, in no particular order |
| `h3_grid_disk_distances(origin, k)` | `cell`, `distance` | Each cell within `k` cells of the origin, with its distance in cells |
| `h3_grid_ring(origin, k)` | `cell` | Each cell that is exactly `k` cells from the origin, in no particular order |
| `h3_grid_path_cells(origin, destination)` | `cell` | Each cell on a line from the origin to the destination, in that order |

## Regions

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_polygon_wkt_to_cells(polygon, res)`, `h3_polygon_geojson_to_cells(polygon, res)` | `cell` | Each cell at a resolution whose center is in the polygon, in no particular order |
| `h3_polygon_wkt_to_cells_experimental(polygon, res [, containment])`, `h3_polygon_geojson_to_cells_experimental(polygon, res [, containment])` | `cell` | Each cell at a resolution that is in the polygon, as `containment` defines it |
| `h3_polygon_wkt_to_cells_string(polygon, res)`, `h3_polygon_geojson_to_cells_string(polygon, res)` | `cell` | Each cell at a resolution whose center is in the polygon, as `TEXT` |
| `h3_polygon_wkt_to_cells_experimental_string(polygon, res [, containment])`, `h3_polygon_geojson_to_cells_experimental_string(polygon, res [, containment])` | `cell` | Each cell at a resolution that is in the polygon, as `containment` defines it, as `TEXT` |

Aggregate functions, which take a cell from each row of a group:

| Function | Returns |
| --- | --- |
| `h3_cells_to_multi_polygon_wkt(cell)` | The outline of the cells as a WKT `MULTIPOLYGON` |
| `h3_cells_to_multi_polygon_geojson(cell)` | The outline of the cells as a GeoJSON `MultiPolygon` |

## Directed edges

Each function is described in the [directed edges reference](docs/api/directed-edges.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_cells_to_directed_edge(origin, destination)` | The directed edge between two neighboring cells |
| `h3_is_valid_directed_edge(edge)` | 1 if the value is a valid directed edge, otherwise 0 |
| `h3_get_directed_edge_origin(edge)` | The cell the edge starts from |
| `h3_get_directed_edge_destination(edge)` | The cell the edge leads to |
| `h3_reverse_directed_edge(edge)` | The edge in the opposite direction |
| `h3_directed_edge_to_boundary_wkt(edge)` | The edge as a WKT `LINESTRING` |
| `h3_directed_edge_to_boundary_geojson(edge)` | The edge as a GeoJSON `LineString` |
| `h3_directed_edge_to_boundary_wkb(edge)` | The edge as a WKB `LINESTRING`, a `BLOB` |
| `h3_directed_edge_to_boundary_spatialite(edge)` | The edge as a SpatiaLite `LINESTRING` geometry |
| `h3_directed_edge_to_boundary_gpkg(edge)` | The edge as a GeoPackage `LINESTRING` geometry |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_origin_to_directed_edges(origin)` | `edge` | Each directed edge that starts from the cell |
| `h3_directed_edge_to_cells(edge)` | `cell` | The origin of the edge, then its destination |

## Vertexes

Each function is described in the [vertexes reference](docs/api/vertexes.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_cell_to_vertex(cell, vertex_num)` | A vertex of a cell, numbered from 0 |
| `h3_vertex_to_lat(vertex)`, `h3_vertex_to_lng(vertex)` | The location of a vertex |
| `h3_vertex_to_latlng_wkt(vertex)` | The location of a vertex as a WKT `POINT` |
| `h3_vertex_to_latlng_geojson(vertex)` | The location of a vertex as a GeoJSON `Point` |
| `h3_vertex_to_latlng_wkb(vertex)` | The location of a vertex as a WKB `POINT`, a `BLOB` |
| `h3_vertex_to_latlng_spatialite(vertex)` | The location of a vertex as a SpatiaLite `POINT` geometry |
| `h3_vertex_to_latlng_gpkg(vertex)` | The location of a vertex as a GeoPackage `POINT` geometry |
| `h3_is_valid_vertex(vertex)` | 1 if the value is a valid vertex, otherwise 0 |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_cell_to_vertexes(cell)` | `vertex` | Each vertex of the cell |
| `h3_edge_to_vertexes(edge)` | `vertex` | The vertex the edge starts at, then the one it ends at |

## Measurement

Each function is described in the [measurement reference](docs/api/measurement.md), with examples.

* Length units: `'km'`, `'m'` or `'rads'`
* Area units: `'km^2'`, `'m^2'` or `'rads^2'` (may also be written as `'km2'`, `'m2'` or `'rads2'`)

Note: averages do not support radians.

| Function | Returns |
| --- | --- |
| `h3_cell_area(cell, unit)` | The area of a cell |
| `h3_edge_length(edge, unit)` | The length of a directed edge |
| `h3_get_hexagon_area_avg(res, unit)` | The average area of a hexagon at a resolution |
| `h3_get_hexagon_edge_length_avg(res, unit)` | The average edge length of a hexagon at a resolution |
| `h3_great_circle_distance(lat1, lng1, lat2, lng2, unit)` | The distance between two points |

## Miscellaneous

Each function is described in the [miscellaneous reference](docs/api/miscellaneous.md), with examples.

| Function | Returns |
| --- | --- |
| `h3_get_num_cells(res)` | How many cells there are at a resolution |
| `h3_res0_cell_count()` | How many resolution 0 cells there are, constant 122 |
| `h3_pentagon_count()` | How many pentagons there are at each resolution, constant 12 |
| `h3_degs_to_rads(degrees)` | An angle in degrees converted to radians |
| `h3_rads_to_degs(radians)` | An angle in radians converted to degrees |
| `h3_version()` | The version of H3 built into the extension, such as `4.6.0` |

Table functions:

| Function | Columns | Returns a row for |
| --- | --- | --- |
| `h3_get_res0_cells()` | `cell` | Each of the 122 cells at resolution 0 |
| `h3_get_pentagons(res)` | `cell` | Each of the 12 pentagons at a resolution |
| `h3_get_res0_cells_string()`, `h3_get_pentagons_string(res)` | `cell` | The same, with each cell as `TEXT` |

# Conventions

* Latitude and longitude are in degrees, both as arguments and as results.
* H3 indexes are accepted as `INTEGER` or as hexadecimal `TEXT`, such as `'8928308280fffff'`.
* When indexes are passed as `TEXT` or `INTEGER` the return type will match. If a function accepts multiple indexes, the types should match.
* Text indexes are in canonical form (no leading zeros, lower case).
* Functions that create an index, such as `h3_latlng_to_cell`, return `INTEGER`. Each has a variant with a `_string` suffix that returns `TEXT`.
* An `INTEGER` index never equals a `TEXT` one in SQLite, so prefer to store indexes in one form.
* A function returns `NULL` if any of its arguments is `NULL`.
* H3 function calls that encounter an error will fail the query. This includes an argument of the wrong type. The error message starts with the function's name, for example `h3_latlng_to_cell: Resolution argument was outside of acceptable range`.
* As in H3 itself, most functions do not check that an index is valid first, and may return a meaningless result for one that is not. Use `h3_is_valid_cell` to check.

## Geometry output

Coordinates are in degrees, longitude first. Note that coordinates are not split at the antimeridian.

A GeoJSON result is treated as JSON by the SQLite JSON functions, so this gives a GeoJSON `Feature` with a geometry object rather than a string:

```sqlite
select json_object(
  'type', 'Feature',
  'geometry', h3_cell_to_boundary_geojson(cell),
  'properties', json_object('cell', h3_h3_to_string(cell)));
```

WKB results are little endian and carry no SRID.

## SpatiaLite

The `_spatialite` functions return a geometry in the `BLOB` format of [SpatiaLite](https://www.gaia-gis.it/fossil/libspatialite/index), with SRID 4326. SpatiaLite functions accept it as it is, and it can be stored in a geometry column. This extension does not need SpatiaLite to produce it.

```sqlite
.load ./libh3ext
.load mod_spatialite
select AsText(ST_Centroid(h3_cell_to_boundary_spatialite('8928308280fffff')));
-- POINT(-122.418459 37.776702)
```

In the other direction, pass the coordinates of a SpatiaLite point:

```sqlite
select h3_latlng_to_cell(ST_Y(geom), ST_X(geom), 9) from points;
```

## GeoPackage

The `_gpkg` functions return a geometry in the `BLOB` format of [GeoPackage](https://www.geopackage.org/), with SRS 4326. It can be stored in the geometry column of a feature table in a GeoPackage (made by a tool such as QGIS or GDAL):

```sqlite
.load ./libh3ext
insert into cells (cell, geom)
  select cell, h3_cell_to_boundary_gpkg(cell) from places;
```

If the table has a spatial index, its triggers call functions such as `ST_IsEmpty`, which the `sqlite3` shell does not have. Load SpatiaLite as well, which provides them, or make the table without a spatial index.

# Table functions

H3 functions that return several values are table functions. They are used in the `FROM` clause:

```sqlite
select cell from h3_grid_disk('8928308280fffff', 1);
```

An argument can come from a table that is earlier in the `FROM` clause. This gives each cell of a table with its neighbors:

```sqlite
select places.cell, disk.cell as neighbor
from places, h3_grid_disk(places.cell, 1) as disk
where disk.cell <> places.cell;
```

A table function returns no rows if any of its arguments is `NULL`.

A set of cells, such as the argument of `h3_compact_cells`, is a JSON array of H3 indexes. Each is an `INTEGER` or hexadecimal `TEXT`. The cells are returned in the form of the first one. `json_group_array` makes one from the rows of a query:

```sqlite
select cell from h3_compact_cells((select json_group_array(cell) from places));
```

A polygon is the text of a WKT `POLYGON` for the `h3_polygon_wkt_to_cells` functions, or of a GeoJSON `Polygon` for the `h3_polygon_geojson_to_cells` functions. These are the formats that `h3_cell_to_boundary_wkt` and `h3_cell_to_boundary_geojson` return. This gives the cells from a polygon:

```sqlite
select cell from h3_polygon_wkt_to_cells('POLYGON((-122.52 37.70,-122.35 37.70,-122.35 37.82,-122.52 37.82,-122.52 37.70))', 8);
```

`containment` is `'center'` for cells whose center is in the polygon, which is the default, `'full'` for cells that are entirely in it, `'overlapping'` for cells that overlap it at all, or `'overlapping_bbox'` for cells whose bounding box overlaps it.

# Test

Install `sqlite3` on Debian like systems, then in the build directory run:

```bash
ctest --output-on-failure
```

Tests are in [test](https://github.com/isaacbrodsky/h3-sqlite3/tree/master/test). The examples in the function reference in `docs/api` are also run as a test, and have to print the output that follows them.

The tests of the binary geometries against SpatiaLite are run only if `sqlite3` can load `mod_spatialite` (`libsqlite3-mod-spatialite` on Debian like systems). Add `-DREQUIRE_SPATIALITE=ON` to the `cmake` command to fail instead of leaving them out.

For a coverage report, which needs `gcc` and `lcov`:

```bash
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON ..
make coverage
```

To run the tests under a memory or undefined behavior checker, add one of these to the `cmake` command, then build and run `ctest` as usual:

* `-DENABLE_UBSAN=ON` builds the extension and H3 with UBSan.
* `-DENABLE_ASAN=ON` builds the extension and H3 with ASan. This needs `gcc` on Linux.
* `-DENABLE_VALGRIND=ON` runs the tests under Valgrind, which also checks for leaks.

## Fuzzing

There is a fuzzer for each SQL function, in [fuzzers](https://github.com/isaacbrodsky/h3-sqlite3/tree/master/fuzzers). Each one is built from `fuzzers/fuzzer.c`, which decodes its input into the arguments of one call of the function. By default the fuzzers are built without a fuzzing engine, and `ctest` runs each of them on a fixed set of inputs, so that the checkers above check them too.

To fuzz with [libFuzzer](https://llvm.org/docs/LibFuzzer.html), ASan and UBSan, which needs `clang` and its runtime libraries (`libclang-rt-dev` on Debian like systems), use a build directory of its own:

```bash
CC=clang cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_LIBFUZZER=ON ..
make fuzzers
./fuzzer_h3_grid_disk -max_total_time=60
```

Without libFuzzer, a fuzzer runs the files given on its command line as inputs, such as an input that libFuzzer found to fail.

The source should be formatted with `clang-format` 23.

# License

Copyright 2022, 2026 Isaac Brodsky. Licensed under the [Apache 2 License](https://github.com/isaacbrodsky/h3-sqlite3/blob/master/LICENSE).

H3 Copyright 2016 Uber Technologies, Inc.

DGGRID Copyright 2015 Southern Oregon University.
