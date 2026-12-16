# Directed edge functions

A directed edge is an H3 index for the step from one cell to a neighbor. These functions make directed edges and read them. They follow the [H3 directed edge functions](https://h3geo.org/docs/api/uniedge).

## h3_cells_to_directed_edge

```
h3_cells_to_directed_edge(origin, destination)
```

The directed edge from a cell to a neighbor.

* `origin`, `destination`: neighboring cells.
* Returns the directed edge, as `INTEGER` or `TEXT` to match `origin`.
* Fails if the cells are not neighbors.
* H3 function: [cellsToDirectedEdge](https://h3geo.org/docs/api/uniedge#cellstodirectededge)

```sqlite
select h3_cells_to_directed_edge('8928308280fffff', '89283082803ffff');
-- 14928308280fffff
```

## h3_is_valid_directed_edge

```
h3_is_valid_directed_edge(value)
```

Whether a value is a valid directed edge.

* `value`: any value.
* Returns 1 for a valid directed edge, otherwise 0. A value that is not an index at all gives 0 and not an error.
* H3 function: [isValidDirectedEdge](https://h3geo.org/docs/api/uniedge#isvaliddirectededge)

```sqlite
select h3_is_valid_directed_edge('14928308280fffff');
-- 1

select h3_is_valid_directed_edge('8928308280fffff');
-- 0
```

## h3_get_directed_edge_origin

```
h3_get_directed_edge_origin(edge)
```

The cell that a directed edge starts from.

* `edge`: a directed edge.
* Returns the cell, as `INTEGER` or `TEXT` to match `edge`.
* Fails if `edge` is not a directed edge.
* H3 function: [getDirectedEdgeOrigin](https://h3geo.org/docs/api/uniedge#getdirectededgeorigin)

```sqlite
select h3_get_directed_edge_origin('14928308280fffff');
-- 8928308280fffff
```

## h3_get_directed_edge_destination

```
h3_get_directed_edge_destination(edge)
```

The cell that a directed edge leads to.

* `edge`: a directed edge.
* Returns the cell, as `INTEGER` or `TEXT` to match `edge`.
* Fails if `edge` is not a directed edge.
* H3 function: [getDirectedEdgeDestination](https://h3geo.org/docs/api/uniedge#getdirectededgedestination)

```sqlite
select h3_get_directed_edge_destination('14928308280fffff');
-- 89283082803ffff
```

## h3_reverse_directed_edge

```
h3_reverse_directed_edge(edge)
```

The directed edge between the same two cells in the opposite direction.

* `edge`: a directed edge.
* Returns the directed edge, as `INTEGER` or `TEXT` to match `edge`.
* Fails if `edge` is not a directed edge.
* H3 function: [reverseDirectedEdge](https://h3geo.org/docs/api/uniedge#reversedirectededge)

```sqlite
select h3_reverse_directed_edge('14928308280fffff');
-- 139283082803ffff

select h3_get_directed_edge_origin(h3_reverse_directed_edge('14928308280fffff'));
-- 89283082803ffff
```

## h3_directed_edge_to_boundary_wkt

```
h3_directed_edge_to_boundary_wkt(edge)
```

The line between the two cells of a directed edge, as a WKT `LINESTRING`.

* `edge`: a directed edge.
* Returns `TEXT`. Coordinates are in degrees, longitude first.
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToBoundary](https://h3geo.org/docs/api/uniedge#directededgetoboundary)

```sqlite
select h3_directed_edge_to_boundary_wkt('14928308280fffff');
-- LINESTRING(-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934)
```

## h3_directed_edge_to_boundary_geojson

```
h3_directed_edge_to_boundary_geojson(edge)
```

The line between the two cells of a directed edge, as a GeoJSON `LineString`.

* `edge`: a directed edge.
* Returns `TEXT` that the SQLite JSON functions treat as JSON. Coordinates are in degrees, longitude first.
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToBoundary](https://h3geo.org/docs/api/uniedge#directededgetoboundary)

```sqlite
select h3_directed_edge_to_boundary_geojson('14928308280fffff');
-- {"type":"LineString","coordinates":[[-122.419530628073,37.7750196737926],[-122.417199718417,37.7751977828934]]}
```

## h3_directed_edge_to_boundary_wkb

```
h3_directed_edge_to_boundary_wkb(edge)
```

The line between the two cells of a directed edge, as a WKB `LINESTRING`.

* `edge`: a directed edge.
* Returns a `BLOB` of well-known binary, little endian and with no SRID. Coordinates are as for [h3_directed_edge_to_boundary_wkt](#h3_directed_edge_to_boundary_wkt), but are not rounded.
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToBoundary](https://h3geo.org/docs/api/uniedge#directededgetoboundary)

```sqlite
select length(h3_directed_edge_to_boundary_wkb('14928308280fffff'));
-- 41

select hex(substr(h3_directed_edge_to_boundary_wkb('14928308280fffff'), 1, 9));
-- 010200000002000000
```

## h3_directed_edge_to_boundary_spatialite

```
h3_directed_edge_to_boundary_spatialite(edge)
```

The line between the two cells of a directed edge, as a SpatiaLite `LINESTRING` geometry.

* `edge`: a directed edge.
* Returns a `BLOB` that is a SpatiaLite geometry with SRID 4326. SpatiaLite functions accept it as it is, and it can be stored in a geometry column. SpatiaLite is not needed to make it. Coordinates are as for [h3_directed_edge_to_boundary_wkb](#h3_directed_edge_to_boundary_wkb).
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToBoundary](https://h3geo.org/docs/api/uniedge#directededgetoboundary)

```sqlite
select length(h3_directed_edge_to_boundary_spatialite('14928308280fffff'));
-- 80

select hex(substr(h3_directed_edge_to_boundary_spatialite('14928308280fffff'), 1, 6));
-- 0001E6100000
```

## h3_directed_edge_to_boundary_gpkg

```
h3_directed_edge_to_boundary_gpkg(edge)
```

The line between the two cells of a directed edge, as a GeoPackage `LINESTRING` geometry.

* `edge`: a directed edge.
* Returns a `BLOB` that is a GeoPackage geometry with SRS 4326, for the geometry column of a feature table in a GeoPackage. It has a bounding box. Coordinates are as for [h3_directed_edge_to_boundary_wkb](#h3_directed_edge_to_boundary_wkb).
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToBoundary](https://h3geo.org/docs/api/uniedge#directededgetoboundary)

```sqlite
select length(h3_directed_edge_to_boundary_gpkg('14928308280fffff'));
-- 81

select hex(substr(h3_directed_edge_to_boundary_gpkg('14928308280fffff'), 1, 8));
-- 47500003E6100000
```

## h3_origin_to_directed_edges

```
h3_origin_to_directed_edges(origin)
```

The directed edges that start from a cell, one row for each.

A table function, used in the `FROM` clause. It has the column `edge`.

* `origin`: a cell.
* Each row has a directed edge, as `INTEGER` or `TEXT` to match `origin`. There are 6 for a hexagon and 5 for a pentagon.
* `origin` is not checked to be valid. An invalid one gives meaningless rows.
* H3 function: [originToDirectedEdges](https://h3geo.org/docs/api/uniedge#origintodirectededges)

```sqlite
select edge from h3_origin_to_directed_edges('8928308280fffff');
-- 11928308280fffff
-- 12928308280fffff
-- 13928308280fffff
-- 14928308280fffff
-- 15928308280fffff
-- 16928308280fffff
```

## h3_directed_edge_to_cells

```
h3_directed_edge_to_cells(edge)
```

The two cells of a directed edge.

A table function, used in the `FROM` clause. It has the column `cell`.

* `edge`: a directed edge.
* There are two rows: the origin of the edge, then its destination. Each is `INTEGER` or `TEXT` to match `edge`.
* Fails if `edge` is not a directed edge.
* H3 function: [directedEdgeToCells](https://h3geo.org/docs/api/uniedge#directededgetocells)

```sqlite
select cell from h3_directed_edge_to_cells('14928308280fffff');
-- 8928308280fffff
-- 89283082803ffff
```
