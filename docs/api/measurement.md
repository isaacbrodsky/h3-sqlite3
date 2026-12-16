# Measurement functions

These functions give areas, lengths and distances. They follow the measurement functions among the [H3 miscellaneous functions](https://h3geo.org/docs/api/misc), which has one function for each unit where these take the unit as an argument.

A unit is `TEXT`, in lower case:

* Lengths: `'km'`, `'m'` or `'rads'`
* Areas: `'km^2'`, `'m^2'` or `'rads^2'`, which may also be written `'km2'`, `'m2'` or `'rads2'`

The averages, `h3_get_hexagon_area_avg` and `h3_get_hexagon_edge_length_avg`, do not have the radians units. Any other unit fails the query.

## h3_cell_area

```
h3_cell_area(cell, unit)
```

The area of a cell. Cells of one resolution differ in area, so this is the area of this cell and not an average.

* `cell`: a cell.
* `unit`: `'km^2'`, `'m^2'` or `'rads^2'`.
* Returns `REAL`.
* `cell` is not checked to be valid. An invalid one either fails or gives a meaningless result.
* H3 functions: [cellAreaKm2](https://h3geo.org/docs/api/misc#cellareakm2), [cellAreaM2](https://h3geo.org/docs/api/misc#cellaream2), [cellAreaRads2](https://h3geo.org/docs/api/misc#cellarearads2)

```sqlite
select round(h3_cell_area('8928308280fffff', 'm^2'), 1);
-- 109398.2

select round(h3_cell_area('8928308280fffff', 'km2'), 6);
-- 0.109398
```

## h3_edge_length

```
h3_edge_length(edge, unit)
```

The length of a directed edge.

* `edge`: a directed edge.
* `unit`: `'km'`, `'m'` or `'rads'`.
* Returns `REAL`.
* Fails if `edge` is not a directed edge.
* H3 functions: [edgeLengthKm](https://h3geo.org/docs/api/misc#edgelengthkm), [edgeLengthM](https://h3geo.org/docs/api/misc#edgelengthm), [edgeLengthRads](https://h3geo.org/docs/api/misc#edgelengthrads)

```sqlite
select round(h3_edge_length('14928308280fffff', 'm'), 1);
-- 205.8
```

## h3_get_hexagon_area_avg

```
h3_get_hexagon_area_avg(res, unit)
```

The average area of a hexagon at a resolution.

* `res`: the resolution, 0 to 15.
* `unit`: `'km^2'` or `'m^2'`.
* Returns `REAL`.
* Fails if `res` is not 0 to 15.
* H3 functions: [getHexagonAreaAvgKm2](https://h3geo.org/docs/api/misc#gethexagonareaavgkm2), [getHexagonAreaAvgM2](https://h3geo.org/docs/api/misc#gethexagonareaavgm2)

```sqlite
select round(h3_get_hexagon_area_avg(9, 'm^2'), 1);
-- 105332.5
```

## h3_get_hexagon_edge_length_avg

```
h3_get_hexagon_edge_length_avg(res, unit)
```

The average length of an edge of a hexagon at a resolution.

* `res`: the resolution, 0 to 15.
* `unit`: `'km'` or `'m'`.
* Returns `REAL`.
* Fails if `res` is not 0 to 15.
* H3 functions: [getHexagonEdgeLengthAvgKm](https://h3geo.org/docs/api/misc#gethexagonedgelengthavgkm), [getHexagonEdgeLengthAvgM](https://h3geo.org/docs/api/misc#gethexagonedgelengthavgm)

```sqlite
select round(h3_get_hexagon_edge_length_avg(9, 'm'), 1);
-- 200.8
```

## h3_great_circle_distance

```
h3_great_circle_distance(lat1, lng1, lat2, lng2, unit)
```

The distance between two points along the surface of the Earth, taken as a sphere.

* `lat1`, `lng1`: the first point, in degrees.
* `lat2`, `lng2`: the second point, in degrees.
* `unit`: `'km'`, `'m'` or `'rads'`.
* Returns `REAL`.
* H3 functions: [greatCircleDistanceKm](https://h3geo.org/docs/api/misc#greatcircledistancekm), [greatCircleDistanceM](https://h3geo.org/docs/api/misc#greatcircledistancem), [greatCircleDistanceRads](https://h3geo.org/docs/api/misc#greatcircledistancerads)

From San Francisco to New York:

```sqlite
select round(h3_great_circle_distance(37.7759, -122.4180, 40.7128, -74.0060, 'km'), 1);
-- 4128.9
```
