# Miscellaneous functions

These functions give facts about the grid as a whole, convert angles, and tell which version of H3 is built in. They follow the [H3 miscellaneous functions](https://h3geo.org/docs/api/misc).

## h3_get_num_cells

```
h3_get_num_cells(res)
```

How many cells there are at a resolution, pentagons included.

* `res`: the resolution, 0 to 15.
* Returns an `INTEGER`.
* Fails if `res` is not 0 to 15.
* H3 function: [getNumCells](https://h3geo.org/docs/api/misc#getnumcells)

```sqlite
select h3_get_num_cells(0);
-- 122

select h3_get_num_cells(9);
-- 4842432842
```

## h3_res0_cell_count

```
h3_res0_cell_count()
```

How many cells there are at resolution 0, which is always 122.

* H3 function: [res0CellCount](https://h3geo.org/docs/api/misc#res0cellcount)

```sqlite
select h3_res0_cell_count();
-- 122
```

## h3_pentagon_count

```
h3_pentagon_count()
```

How many pentagons there are at each resolution, which is always 12.

* H3 function: [pentagonCount](https://h3geo.org/docs/api/misc#pentagoncount)

```sqlite
select h3_pentagon_count();
-- 12
```

## h3_degs_to_rads

```
h3_degs_to_rads(degrees)
```

An angle in degrees converted to radians.

* `degrees`: a number.
* Returns `REAL`.
* H3 function: [degsToRads](https://h3geo.org/docs/api/misc#degstorads)

```sqlite
select round(h3_degs_to_rads(180), 6);
-- 3.141593
```

## h3_rads_to_degs

```
h3_rads_to_degs(radians)
```

An angle in radians converted to degrees.

* `radians`: a number.
* Returns `REAL`.
* H3 function: [radsToDegs](https://h3geo.org/docs/api/misc#radstodegs)

```sqlite
select round(h3_rads_to_degs(1), 6);
-- 57.29578
```

## h3_version

```
h3_version()
```

The version of H3 built into the extension, such as `4.6.0`. Results can differ between versions of H3, as for [local IJ coordinates](traversal.md#h3_cell_to_local_i).

* Returns `TEXT`.
* H3 macros: `H3_VERSION_MAJOR`, `H3_VERSION_MINOR`, `H3_VERSION_PATCH`

```sqlite
select h3_version();
-- 4.6.0
```

## h3_get_res0_cells

```
h3_get_res0_cells()
```

The 122 cells at resolution 0, one row for each.

A table function, used in the `FROM` clause. It has the column `cell`.

* Each row has a cell, as `INTEGER`.
* H3 function: [getRes0Cells](https://h3geo.org/docs/api/misc#getres0cells)

```sqlite
select count(*) from h3_get_res0_cells();
-- 122

select cell from h3_get_res0_cells() limit 2;
-- 576495936675512319
-- 576531121047601151
```

## h3_get_res0_cells_string

```
h3_get_res0_cells_string()
```

The same as [h3_get_res0_cells](#h3_get_res0_cells), but each cell is `TEXT`.

```sqlite
select cell from h3_get_res0_cells_string() limit 2;
-- 8001fffffffffff
-- 8003fffffffffff
```

## h3_get_pentagons

```
h3_get_pentagons(res)
```

The 12 pentagons at a resolution, one row for each.

A table function, used in the `FROM` clause. It has the column `cell`.

* `res`: the resolution, 0 to 15.
* Each row has a cell, as `INTEGER`.
* Fails if `res` is not 0 to 15.
* H3 function: [getPentagons](https://h3geo.org/docs/api/misc#getpentagons)

```sqlite
select count(*) from h3_get_pentagons(9);
-- 12

select cell from h3_get_pentagons(0) limit 2;
-- 576636674163867647
-- 576988517884755967
```

## h3_get_pentagons_string

```
h3_get_pentagons_string(res)
```

The same as [h3_get_pentagons](#h3_get_pentagons), but each cell is `TEXT`.

```sqlite
select cell from h3_get_pentagons_string(0) limit 2;
-- 8009fffffffffff
-- 801dfffffffffff
```
