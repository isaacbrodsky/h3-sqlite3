# Grid traversal functions

These functions relate cells to the cells around them. They follow the [H3 grid traversal functions](https://h3geo.org/docs/api/traversal).

The cells given to one call must have the same resolution.

## h3_grid_distance

```
h3_grid_distance(origin, destination)
```

The distance between two cells, counted in cells: the fewest steps between neighbors that lead from one to the other.

* `origin`, `destination`: cells of the same resolution.
* Returns an `INTEGER`.
* Fails if the cells have different resolutions, are too far apart, or are on opposite sides of a pentagon.
* H3 function: [gridDistance](https://h3geo.org/docs/api/traversal#griddistance)

```sqlite
select h3_grid_distance('8928308280fffff', '89283082803ffff');
-- 1

select h3_grid_distance('8928308280fffff', '89283082a67ffff');
-- 9
```

## h3_are_neighbor_cells

```
h3_are_neighbor_cells(origin, destination)
```

Whether two cells share an edge.

* `origin`, `destination`: cells of the same resolution.
* Returns 1 or 0. A cell is not a neighbor of itself.
* Fails if the cells have different resolutions or one is not a valid cell.
* H3 function: [areNeighborCells](https://h3geo.org/docs/api/uniedge#areneighborcells)

```sqlite
select h3_are_neighbor_cells('8928308280fffff', '89283082803ffff');
-- 1

select h3_are_neighbor_cells('8928308280fffff', '89283082a67ffff');
-- 0
```

## h3_cell_to_local_i

```
h3_cell_to_local_i(origin, cell)
```

The I coordinate of a cell in the local IJ coordinate system anchored at an origin cell.

Local IJ coordinates are a pair of integers that place the cells around an origin on two axes 120 degrees apart. They are only meaningful with the same origin, and may differ between versions of H3.

* `origin`: the cell that anchors the coordinate system.
* `cell`: the cell to locate, of the same resolution.
* Returns an `INTEGER`.
* Fails if the cells have different resolutions, are too far apart, or are on opposite sides of a pentagon.
* H3 function: [cellToLocalIj](https://h3geo.org/docs/api/traversal#celltolocalij)

```sqlite
select h3_cell_to_local_i('8928308280fffff', '89283082803ffff');
-- 1120
```

## h3_cell_to_local_j

```
h3_cell_to_local_j(origin, cell)
```

The J coordinate of a cell in the local IJ coordinate system anchored at an origin cell. See [h3_cell_to_local_i](#h3_cell_to_local_i).

```sqlite
select h3_cell_to_local_j('8928308280fffff', '89283082803ffff');
-- 616
```

## h3_local_ij_to_cell

```
h3_local_ij_to_cell(origin, i, j)
```

The cell at local IJ coordinates. This is the reverse of [h3_cell_to_local_i](#h3_cell_to_local_i) and [h3_cell_to_local_j](#h3_cell_to_local_j).

* `origin`: the cell that anchors the coordinate system.
* `i`, `j`: the coordinates.
* Returns the cell, as `INTEGER` or `TEXT` to match `origin`.
* Fails if there is no cell at those coordinates, or it is too far from the origin or across a pentagon from it.
* H3 function: [localIjToCell](https://h3geo.org/docs/api/traversal#localijtocell)

```sqlite
select h3_local_ij_to_cell('8928308280fffff', 1119, 616);
-- 8928308280fffff

select h3_local_ij_to_cell('8928308280fffff', 1120, 616);
-- 89283082803ffff
```
