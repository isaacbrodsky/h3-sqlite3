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
