# Indexing functions

These functions convert between points and cells. They follow the [H3 indexing functions](https://h3geo.org/docs/api/indexing).

Latitude and longitude are in degrees.

## h3_latlng_to_cell

```
h3_latlng_to_cell(lat, lng, res)
```

The cell that contains a point.

* `lat`, `lng`: the point, in degrees.
* `res`: the resolution of the cell, 0 to 15.
* Returns the index of the cell, as `INTEGER`.
* Fails if `res` is not 0 to 15, or if `lat` or `lng` is not finite.
* H3 function: [latLngToCell](https://h3geo.org/docs/api/indexing#latlngtocell)

```sqlite
select h3_latlng_to_cell(37.7759, -122.4180, 9);
-- 617700169958293503
```

## h3_latlng_to_cell_string

```
h3_latlng_to_cell_string(lat, lng, res)
```

The same as [h3_latlng_to_cell](#h3_latlng_to_cell), but returns the index as `TEXT`.

```sqlite
select h3_latlng_to_cell_string(37.7759, -122.4180, 9);
-- 8928308280fffff
```

## h3_cell_to_lat

```
h3_cell_to_lat(cell)
```

The latitude of the center of a cell.

* `cell`: a cell.
* Returns the latitude in degrees, as `REAL`.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select round(h3_cell_to_lat('8928308280fffff'), 6);
-- 37.776702
```

## h3_cell_to_lng

```
h3_cell_to_lng(cell)
```

The longitude of the center of a cell.

* `cell`: a cell.
* Returns the longitude in degrees, as `REAL`.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select round(h3_cell_to_lng('8928308280fffff'), 6);
-- -122.418459
```

## h3_cell_to_latlng_wkt

```
h3_cell_to_latlng_wkt(cell)
```

The center of a cell as a WKT `POINT`.

* `cell`: a cell.
* Returns `TEXT`. Coordinates are in degrees, longitude first.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select h3_cell_to_latlng_wkt('8928308280fffff');
-- POINT(-122.418459323183 37.7767023494357)
```

## h3_cell_to_latlng_geojson

```
h3_cell_to_latlng_geojson(cell)
```

The center of a cell as a GeoJSON `Point`.

* `cell`: a cell.
* Returns `TEXT` that the SQLite JSON functions treat as JSON. Coordinates are as for [h3_cell_to_latlng_wkt](#h3_cell_to_latlng_wkt).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select h3_cell_to_latlng_geojson('8928308280fffff');
-- {"type":"Point","coordinates":[-122.418459323183,37.7767023494357]}
```

## h3_cell_to_latlng_wkb

```
h3_cell_to_latlng_wkb(cell)
```

The center of a cell as a WKB `POINT`.

* `cell`: a cell.
* Returns a `BLOB` of well-known binary, little endian and with no SRID. Coordinates are as for [h3_cell_to_latlng_wkt](#h3_cell_to_latlng_wkt), but are not rounded.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select length(h3_cell_to_latlng_wkb('8928308280fffff'));
-- 21

select hex(substr(h3_cell_to_latlng_wkb('8928308280fffff'), 1, 5));
-- 0101000000
```

## h3_cell_to_latlng_spatialite

```
h3_cell_to_latlng_spatialite(cell)
```

The center of a cell as a SpatiaLite `POINT` geometry.

* `cell`: a cell.
* Returns a `BLOB` that is a SpatiaLite geometry with SRID 4326. SpatiaLite functions accept it as it is, and it can be stored in a geometry column. SpatiaLite is not needed to make it. Coordinates are as for [h3_cell_to_latlng_wkb](#h3_cell_to_latlng_wkb).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select length(h3_cell_to_latlng_spatialite('8928308280fffff'));
-- 60

select hex(substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 1, 6));
-- 0001E6100000
```

## h3_cell_to_latlng_gpkg

```
h3_cell_to_latlng_gpkg(cell)
```

The center of a cell as a GeoPackage `POINT` geometry.

* `cell`: a cell.
* Returns a `BLOB` that is a GeoPackage geometry with SRS 4326, for the geometry column of a feature table in a GeoPackage. It has no bounding box, which is how GDAL writes a point. Coordinates are as for [h3_cell_to_latlng_wkb](#h3_cell_to_latlng_wkb).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToLatLng](https://h3geo.org/docs/api/indexing#celltolatlng)

```sqlite
select length(h3_cell_to_latlng_gpkg('8928308280fffff'));
-- 29

select hex(substr(h3_cell_to_latlng_gpkg('8928308280fffff'), 1, 8));
-- 47500001E6100000
```

## h3_cell_to_boundary_wkt

```
h3_cell_to_boundary_wkt(cell)
```

The outline of a cell as a WKT `POLYGON`.

* `cell`: a cell.
* Returns `TEXT`. Coordinates are in degrees, longitude first. The ring is closed, so the first point is repeated at the end. It is not split where it crosses the antimeridian.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToBoundary](https://h3geo.org/docs/api/indexing#celltoboundary)

```sqlite
select h3_cell_to_boundary_wkt('8928308280fffff');
-- POLYGON((-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934))
```

## h3_cell_to_boundary_geojson

```
h3_cell_to_boundary_geojson(cell)
```

The outline of a cell as a GeoJSON `Polygon`.

* `cell`: a cell.
* Returns `TEXT` that the SQLite JSON functions treat as JSON, so `json_object('geometry', h3_cell_to_boundary_geojson(cell))` holds a geometry object and not a string. Coordinates are as for [h3_cell_to_boundary_wkt](#h3_cell_to_boundary_wkt).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToBoundary](https://h3geo.org/docs/api/indexing#celltoboundary)

```sqlite
select h3_cell_to_boundary_geojson('8928308280fffff');
-- {"type":"Polygon","coordinates":[[[-122.417199718417,37.7751977828934],[-122.416128357793,37.7768804484023],[-122.417387976176,37.7783850049309],[-122.419718954148,37.7782068726224],[-122.420790245419,37.7765242069932],[-122.419530628073,37.7750196737926],[-122.417199718417,37.7751977828934]]]}

select json_array_length(h3_cell_to_boundary_geojson('8928308280fffff'), '$.coordinates[0]');
-- 7
```

## h3_cell_to_boundary_wkb

```
h3_cell_to_boundary_wkb(cell)
```

The outline of a cell as a WKB `POLYGON`.

* `cell`: a cell.
* Returns a `BLOB` of well-known binary, little endian and with no SRID. Coordinates are as for [h3_cell_to_boundary_wkt](#h3_cell_to_boundary_wkt), but are not rounded.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToBoundary](https://h3geo.org/docs/api/indexing#celltoboundary)

```sqlite
select length(h3_cell_to_boundary_wkb('8928308280fffff'));
-- 125

select hex(substr(h3_cell_to_boundary_wkb('8928308280fffff'), 1, 13));
-- 01030000000100000007000000
```

## h3_cell_to_boundary_spatialite

```
h3_cell_to_boundary_spatialite(cell)
```

The outline of a cell as a SpatiaLite `POLYGON` geometry.

* `cell`: a cell.
* Returns a `BLOB` that is a SpatiaLite geometry with SRID 4326. SpatiaLite functions accept it as it is, and it can be stored in a geometry column. SpatiaLite is not needed to make it. Coordinates are as for [h3_cell_to_boundary_wkb](#h3_cell_to_boundary_wkb).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToBoundary](https://h3geo.org/docs/api/indexing#celltoboundary)

```sqlite
select length(h3_cell_to_boundary_spatialite('8928308280fffff'));
-- 164

select hex(substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 1, 6));
-- 0001E6100000
```

## h3_cell_to_boundary_gpkg

```
h3_cell_to_boundary_gpkg(cell)
```

The outline of a cell as a GeoPackage `POLYGON` geometry.

* `cell`: a cell.
* Returns a `BLOB` that is a GeoPackage geometry with SRS 4326, for the geometry column of a feature table in a GeoPackage. It has a bounding box. Coordinates are as for [h3_cell_to_boundary_wkb](#h3_cell_to_boundary_wkb).
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 function: [cellToBoundary](https://h3geo.org/docs/api/indexing#celltoboundary)

```sqlite
select length(h3_cell_to_boundary_gpkg('8928308280fffff'));
-- 165

select hex(substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 1, 8));
-- 47500003E6100000
```
