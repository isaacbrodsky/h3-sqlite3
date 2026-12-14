# Miscellaneous functions

These functions give facts about the grid as a whole, and convert angles. They follow the [H3 miscellaneous functions](https://h3geo.org/docs/api/misc).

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
