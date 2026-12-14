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
