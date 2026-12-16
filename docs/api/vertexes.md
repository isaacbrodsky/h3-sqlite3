# Vertex functions

A vertex is an H3 index for a corner of a cell. The cells that meet at a corner share one vertex index. These functions follow the [H3 vertex functions](https://h3geo.org/docs/api/vertex).

## h3_cell_to_vertex

```
h3_cell_to_vertex(cell, vertex_num)
```

A vertex of a cell.

* `cell`: a cell.
* `vertex_num`: which vertex, 0 to 5 for a hexagon and 0 to 4 for a pentagon.
* Returns the vertex, as `INTEGER` or `TEXT` to match `cell`.
* Fails if `vertex_num` is out of range.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToVertex](https://h3geo.org/docs/api/vertex#celltovertex)

```sqlite
select h3_cell_to_vertex('8928308280fffff', 0);
-- 229283082803ffff
```

## h3_vertex_to_lat

```
h3_vertex_to_lat(vertex)
```

The latitude of a vertex.

* `vertex`: a vertex.
* Returns the latitude in degrees, as `REAL`.
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select round(h3_vertex_to_lat('229283082803ffff'), 6);
-- 37.775198
```

## h3_vertex_to_lng

```
h3_vertex_to_lng(vertex)
```

The longitude of a vertex.

* `vertex`: a vertex.
* Returns the longitude in degrees, as `REAL`.
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select round(h3_vertex_to_lng('229283082803ffff'), 6);
-- -122.4172
```

## h3_vertex_to_latlng_wkt

```
h3_vertex_to_latlng_wkt(vertex)
```

The location of a vertex as a WKT `POINT`.

* `vertex`: a vertex.
* Returns `TEXT`. Coordinates are in degrees, longitude first.
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select h3_vertex_to_latlng_wkt('229283082803ffff');
-- POINT(-122.417199718417 37.7751977828934)
```

## h3_vertex_to_latlng_geojson

```
h3_vertex_to_latlng_geojson(vertex)
```

The location of a vertex as a GeoJSON `Point`.

* `vertex`: a vertex.
* Returns `TEXT` that the SQLite JSON functions treat as JSON. Coordinates are as for [h3_vertex_to_latlng_wkt](#h3_vertex_to_latlng_wkt).
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select h3_vertex_to_latlng_geojson('229283082803ffff');
-- {"type":"Point","coordinates":[-122.417199718417,37.7751977828934]}
```

## h3_vertex_to_latlng_wkb

```
h3_vertex_to_latlng_wkb(vertex)
```

The location of a vertex as a WKB `POINT`.

* `vertex`: a vertex.
* Returns a `BLOB` of well-known binary, little endian and with no SRID. Coordinates are as for [h3_vertex_to_latlng_wkt](#h3_vertex_to_latlng_wkt), but are not rounded.
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select length(h3_vertex_to_latlng_wkb('229283082803ffff'));
-- 21

select hex(substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 1, 5));
-- 0101000000
```

## h3_vertex_to_latlng_spatialite

```
h3_vertex_to_latlng_spatialite(vertex)
```

The location of a vertex as a SpatiaLite `POINT` geometry.

* `vertex`: a vertex.
* Returns a `BLOB` that is a SpatiaLite geometry with SRID 4326. SpatiaLite functions accept it as it is, and it can be stored in a geometry column. SpatiaLite is not needed to make it. Coordinates are as for [h3_vertex_to_latlng_wkb](#h3_vertex_to_latlng_wkb).
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select length(h3_vertex_to_latlng_spatialite('229283082803ffff'));
-- 60

select hex(substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 1, 6));
-- 0001E6100000
```

## h3_vertex_to_latlng_gpkg

```
h3_vertex_to_latlng_gpkg(vertex)
```

The location of a vertex as a GeoPackage `POINT` geometry.

* `vertex`: a vertex.
* Returns a `BLOB` that is a GeoPackage geometry with SRS 4326, for the geometry column of a feature table in a GeoPackage. It has no bounding box, which is how GDAL writes a point. Coordinates are as for [h3_vertex_to_latlng_wkb](#h3_vertex_to_latlng_wkb).
* `vertex` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [vertexToLatLng](https://h3geo.org/docs/api/vertex#vertextolatlng)

```sqlite
select length(h3_vertex_to_latlng_gpkg('229283082803ffff'));
-- 29

select hex(substr(h3_vertex_to_latlng_gpkg('229283082803ffff'), 1, 8));
-- 47500001E6100000
```

## h3_is_valid_vertex

```
h3_is_valid_vertex(value)
```

Whether a value is a valid vertex.

* `value`: any value.
* Returns 1 for a valid vertex, otherwise 0. A value that is not an index at all gives 0 and not an error.
* H3 function: [isValidVertex](https://h3geo.org/docs/api/vertex#isvalidvertex)

```sqlite
select h3_is_valid_vertex('229283082803ffff');
-- 1

select h3_is_valid_vertex('8928308280fffff');
-- 0
```

## h3_cell_to_vertexes

```
h3_cell_to_vertexes(cell)
```

The vertexes of a cell, one row for each.

A table function, used in the `FROM` clause. It has the column `vertex`.

* `cell`: a cell.
* Each row has a vertex, as `INTEGER` or `TEXT` to match `cell`. There are 6 for a hexagon and 5 for a pentagon, in the order of the `vertex_num` of [h3_cell_to_vertex](#h3_cell_to_vertex).
* `cell` is not checked to be valid. An invalid one gives meaningless rows.
* H3 function: [cellToVertexes](https://h3geo.org/docs/api/vertex#celltovertexes)

```sqlite
select vertex from h3_cell_to_vertexes('8928308280fffff');
-- 229283082803ffff
-- 23928308280bffff
-- 22928308280fffff
-- 23928308280fffff
-- 229283082807ffff
-- 239283082803ffff
```

## h3_edge_to_vertexes

```
h3_edge_to_vertexes(edge)
```

The two vertexes at the ends of a directed edge.

A table function, used in the `FROM` clause. It has the column `vertex`.

* `edge`: a directed edge.
* There are two rows: the vertex the edge starts at, then the one it ends at. Each is `INTEGER` or `TEXT` to match `edge`.
* Fails if `edge` is not a directed edge.
* H3 function: `edgeToVertexes`

```sqlite
select vertex from h3_edge_to_vertexes('14928308280fffff');
-- 239283082803ffff
-- 229283082803ffff
```
