-- Traversal functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_grid_distance('8928308280fffff', '872830828ffffff') -- expect: h3_grid_distance: Cell arguments had incompatible resolutions
select h3_grid_distance(1.5, '8928308280fffff') -- expect: h3_grid_distance: H3 index must be an INTEGER or hexadecimal TEXT
select h3_grid_distance('8928308280fffff', 1.5) -- expect: h3_grid_distance: H3 index must be an INTEGER or hexadecimal TEXT
select h3_are_neighbor_cells('8928308280fffff', '872830828ffffff') -- expect: h3_are_neighbor_cells: Cell arguments had incompatible resolutions
select h3_are_neighbor_cells(1.5, '8928308280fffff') -- expect: h3_are_neighbor_cells: H3 index must be an INTEGER or hexadecimal TEXT
select h3_are_neighbor_cells('8928308280fffff', 1.5) -- expect: h3_are_neighbor_cells: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_local_i('8928308280fffff', '872830828ffffff') -- expect: h3_cell_to_local_i: Cell arguments had incompatible resolutions
select h3_cell_to_local_j('8928308280fffff', '872830828ffffff') -- expect: h3_cell_to_local_j: Cell arguments had incompatible resolutions
select h3_cell_to_local_i(1.5, '8928308280fffff') -- expect: h3_cell_to_local_i: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_local_j('8928308280fffff', 1.5) -- expect: h3_cell_to_local_j: H3 index must be an INTEGER or hexadecimal TEXT
select h3_local_ij_to_cell('80fffffffffffff', 0, 0) -- expect: h3_local_ij_to_cell: Cell argument was not valid
select h3_local_ij_to_cell(1.5, 0, 0) -- expect: h3_local_ij_to_cell: H3 index must be an INTEGER or hexadecimal TEXT
select h3_local_ij_to_cell('8928308280fffff', 'x', 0) -- expect: h3_local_ij_to_cell: expected an integer argument
select h3_local_ij_to_cell('8928308280fffff', 0, 'x') -- expect: h3_local_ij_to_cell: expected an integer argument
