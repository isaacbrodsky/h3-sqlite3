# Index inspection functions

These functions read the parts of an H3 index, check that one is valid, and convert between its `INTEGER` and `TEXT` forms. They follow the [H3 index inspection functions](https://h3geo.org/docs/api/inspection).

## h3_get_resolution

```
h3_get_resolution(index)
```

The resolution of an index.

* `index`: a cell, directed edge or vertex.
* Returns an `INTEGER` from 0 to 15. The index is not checked, so the result for an invalid one has no meaning.
* H3 function: [getResolution](https://h3geo.org/docs/api/inspection#getresolution)

```sqlite
select h3_get_resolution('8928308280fffff');
-- 9
```

## h3_get_base_cell_number

```
h3_get_base_cell_number(index)
```

The number of the resolution 0 cell that an index is inside.

* `index`: a cell, directed edge or vertex.
* Returns an `INTEGER` from 0 to 121. The index is not checked, so the result for an invalid one has no meaning.
* H3 function: [getBaseCellNumber](https://h3geo.org/docs/api/inspection#getbasecellnumber)

```sqlite
select h3_get_base_cell_number('8928308280fffff');
-- 20
```

## h3_get_index_digit

```
h3_get_index_digit(index, res)
```

The digit of an index at a resolution, which says which child of the cell at the resolution above it is in.

* `index`: a cell, directed edge or vertex.
* `res`: the resolution of the digit, 1 to 15.
* Returns an `INTEGER` from 0 to 6, or 7 for a resolution finer than that of the index.
* Fails if `res` is not 1 to 15.
* H3 function: [getIndexDigit](https://h3geo.org/docs/api/inspection#getindexdigit)

```sqlite
select h3_get_index_digit('8928308280fffff', 2);
-- 6

select h3_get_index_digit('8928308280fffff', 10);
-- 7
```

## h3_construct_cell

```
h3_construct_cell(res, base_cell, digit, ...)
```

The cell made of these components. This is the reverse of [h3_get_resolution](#h3_get_resolution), [h3_get_base_cell_number](#h3_get_base_cell_number) and [h3_get_index_digit](#h3_get_index_digit).

* `res`: the resolution of the cell, 0 to 15.
* `base_cell`: the base cell number, 0 to 121.
* `digit, ...`: one digit for each resolution from 1 to `res`, so `res` more arguments. Each is 0 to 6.
* Returns the index of the cell, as `INTEGER`.
* Fails if the number of digits is not `res`, or if the components do not make a valid cell.
* H3 function: [constructCell](https://h3geo.org/docs/api/inspection#constructcell)

```sqlite
select h3_h3_to_string(h3_construct_cell(3, 20, 0, 6, 0));
-- 832830fffffffff

select h3_h3_to_string(h3_cell_to_parent('8928308280fffff', 3));
-- 832830fffffffff
```

## h3_construct_cell_string

```
h3_construct_cell_string(res, base_cell, digit, ...)
```

The same as [h3_construct_cell](#h3_construct_cell), but returns the index as `TEXT`.

```sqlite
select h3_construct_cell_string(0, 20);
-- 8029fffffffffff
```

## h3_string_to_h3

```
h3_string_to_h3(index)
```

An index as an `INTEGER`.

* `index`: an index as `TEXT`, 1 to 16 hexadecimal digits in either case. An `INTEGER` is also accepted, and returned unchanged.
* Returns `INTEGER`. The index is not checked to be valid.
* Fails if the text is not 1 to 16 hexadecimal digits.
* H3 function: [stringToH3](https://h3geo.org/docs/api/inspection#stringtoh3)

```sqlite
select h3_string_to_h3('8928308280fffff');
-- 617700169958293503
```

## h3_h3_to_string

```
h3_h3_to_string(index)
```

An index as hexadecimal `TEXT`.

* `index`: an index as `INTEGER`. `TEXT` is also accepted, and returned in lower case.
* Returns `TEXT`, in lower case and without leading zeros. The index is not checked to be valid.
* H3 function: [h3ToString](https://h3geo.org/docs/api/inspection#h3tostring)

```sqlite
select h3_h3_to_string(617700169958293503);
-- 8928308280fffff
```

## h3_is_valid_cell

```
h3_is_valid_cell(value)
```

Whether a value is a valid cell.

* `value`: any value.
* Returns 1 for a valid cell, otherwise 0. A value that is not an index at all, such as other text or a `REAL`, gives 0 and not an error. Directed edges and vertexes give 0.
* H3 function: [isValidCell](https://h3geo.org/docs/api/inspection#isvalidcell)

```sqlite
select h3_is_valid_cell('8928308280fffff');
-- 1

select h3_is_valid_cell('not a cell');
-- 0
```

## h3_is_valid_index

```
h3_is_valid_index(value)
```

Whether a value is a valid index of any kind: a cell, a directed edge or a vertex.

* `value`: any value.
* Returns 1 for a valid index, otherwise 0. A value that is not an index at all gives 0 and not an error.
* H3 function: [isValidIndex](https://h3geo.org/docs/api/inspection#isvalidindex)

```sqlite
select h3_is_valid_index('8928308280fffff');
-- 1

select h3_is_valid_index(h3_cells_to_directed_edge('8928308280fffff', '89283082803ffff'));
-- 1

select h3_is_valid_index(0);
-- 0
```

## h3_is_res_class_iii

```
h3_is_res_class_iii(index)
```

Whether the resolution of an index has Class III orientation, which is the case for every odd resolution.

* `index`: a cell, directed edge or vertex.
* Returns 1 or 0.
* H3 function: [isResClassIII](https://h3geo.org/docs/api/inspection#isresclassiii)

```sqlite
select h3_is_res_class_iii('8928308280fffff');
-- 1

select h3_is_res_class_iii(h3_cell_to_parent('8928308280fffff', 8));
-- 0
```

## h3_is_pentagon

```
h3_is_pentagon(cell)
```

Whether a cell is one of the 12 pentagons at its resolution.

* `cell`: a cell.
* Returns 1 or 0. An invalid cell gives 0.
* H3 function: [isPentagon](https://h3geo.org/docs/api/inspection#ispentagon)

```sqlite
select h3_is_pentagon('8009fffffffffff');
-- 1

select h3_is_pentagon('8928308280fffff');
-- 0
```

## h3_max_face_count

```
h3_max_face_count(cell)
```

The most icosahedron faces that a cell can intersect.

* `cell`: a cell.
* Returns 2 for a hexagon and 5 for a pentagon.
* H3 function: [maxFaceCount](https://h3geo.org/docs/api/inspection#maxfacecount)

```sqlite
select h3_max_face_count('8928308280fffff');
-- 2

select h3_max_face_count('8009fffffffffff');
-- 5
```

## h3_get_icosahedron_faces

```
h3_get_icosahedron_faces(cell)
```

The faces of the icosahedron that a cell intersects, one row for each.

A table function, used in the `FROM` clause. It has the column `face`.

* `cell`: a cell.
* Each row has the number of a face, an `INTEGER` from 0 to 19. The rows are in no particular order. There are at most as many as [h3_max_face_count](#h3_max_face_count) gives.
* H3 function: [getIcosahedronFaces](https://h3geo.org/docs/api/inspection#geticosahedronfaces)

```sqlite
select face from h3_get_icosahedron_faces('8928308280fffff');
-- 7

select face from h3_get_icosahedron_faces('8009fffffffffff') order by face;
-- 0
-- 1
-- 2
-- 3
-- 4
```
