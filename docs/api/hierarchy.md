# Hierarchy functions

These functions move between the resolutions of the grid: from a cell to the coarser cell that contains it, or to the finer cells inside it. They follow the [H3 hierarchy functions](https://h3geo.org/docs/api/hierarchy).

## h3_cell_to_parent

```
h3_cell_to_parent(cell)
h3_cell_to_parent(cell, res)
```

The ancestor of a cell: the cell at a coarser resolution that contains it.

* `cell`: a cell.
* `res`: the resolution of the ancestor. Without it, the resolution is one coarser than that of `cell`.
* Returns the ancestor, as `INTEGER` or `TEXT` to match `cell`.
* Fails if `res` is finer than the resolution of `cell`, or if `cell` is at resolution 0 and `res` is not given.
* H3 function: [cellToParent](https://h3geo.org/docs/api/hierarchy#celltoparent)

```sqlite
select h3_cell_to_parent('8928308280fffff');
-- 8828308281fffff

select h3_cell_to_parent('8928308280fffff', 5);
-- 85283083fffffff
```

## h3_cell_to_center_child

```
h3_cell_to_center_child(cell)
h3_cell_to_center_child(cell, res)
```

The descendant of a cell at a finer resolution that is at its center.

* `cell`: a cell.
* `res`: the resolution of the descendant. Without it, the resolution is one finer than that of `cell`.
* Returns the descendant, as `INTEGER` or `TEXT` to match `cell`.
* Fails if `res` is coarser than the resolution of `cell` or is more than 15. That includes leaving out `res` for a cell at resolution 15.
* H3 function: [cellToCenterChild](https://h3geo.org/docs/api/hierarchy#celltocenterchild)

```sqlite
select h3_cell_to_center_child('8928308280fffff');
-- 8a28308280c7fff

select h3_cell_to_center_child('8928308280fffff', 12);
-- 8c28308280c01ff
```

## h3_cell_to_children_size

```
h3_cell_to_children_size(cell)
h3_cell_to_children_size(cell, res)
```

How many descendants a cell has at a finer resolution.

* `cell`: a cell.
* `res`: the resolution of the descendants. Without it, the resolution is one finer than that of `cell`.
* Returns an `INTEGER`. A hexagon has 7 children at the next resolution and a pentagon has 6.
* Fails if `res` is coarser than the resolution of `cell` or is more than 15. That includes leaving out `res` for a cell at resolution 15.
* H3 function: [cellToChildrenSize](https://h3geo.org/docs/api/hierarchy#celltochildrensize)

```sqlite
select h3_cell_to_children_size('8928308280fffff');
-- 7

select h3_cell_to_children_size('8928308280fffff', 11);
-- 49

select h3_cell_to_children_size('8009fffffffffff');
-- 6
```

## h3_cell_to_child_pos

```
h3_cell_to_child_pos(child, parent_res)
```

The position of a cell among the descendants of its ancestor at `parent_res`, in the order H3 lists them.

* `child`: a cell.
* `parent_res`: the resolution of the ancestor.
* Returns an `INTEGER` from 0 to one less than the [h3_cell_to_children_size](#h3_cell_to_children_size) of the ancestor.
* Fails if `parent_res` is finer than the resolution of `child`.
* H3 function: [cellToChildPos](https://h3geo.org/docs/api/hierarchy#celltochildpos)

```sqlite
select h3_cell_to_child_pos('8928308280fffff', 7);
-- 3
```

## h3_child_pos_to_cell

```
h3_child_pos_to_cell(pos, parent, child_res)
```

The descendant of a cell at a position. This is the reverse of [h3_cell_to_child_pos](#h3_cell_to_child_pos).

* `pos`: the position, from 0.
* `parent`: a cell.
* `child_res`: the resolution of the descendant.
* Returns the descendant, as `INTEGER` or `TEXT` to match `parent`.
* Fails if `parent` has no descendant at that position, or if `child_res` is coarser than the resolution of `parent`.
* H3 function: [childPosToCell](https://h3geo.org/docs/api/hierarchy#childpostocell)

```sqlite
select h3_child_pos_to_cell(3, '872830828ffffff', 9);
-- 8928308280fffff
```

Together with [h3_cell_to_children_size](#h3_cell_to_children_size), this lists the children of a cell:

```sqlite
with recursive positions(pos) as (
  select 0
  union all
  select pos + 1 from positions
  where pos + 1 < h3_cell_to_children_size('8928308280fffff')
)
select h3_child_pos_to_cell(pos, '8928308280fffff', 10) from positions;
-- 8a28308280c7fff
-- 8a28308280cffff
-- 8a28308280d7fff
-- 8a28308280dffff
-- 8a28308280e7fff
-- 8a28308280effff
-- 8a28308280f7fff
```
