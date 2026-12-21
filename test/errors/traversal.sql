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

-- Traversal functions that give several rows
select * from h3_grid_disk('8928308280fffff', -1) -- expect: h3_grid_disk: Argument was outside of acceptable range
select * from h3_grid_disk('80fffffffffffff', 1) -- expect: h3_grid_disk: Cell argument was not valid
select * from h3_grid_disk('not an index', 1) -- expect: h3_grid_disk: H3 index text must be 1 to 16 hexadecimal digits
select * from h3_grid_disk(1.5, 1) -- expect: h3_grid_disk: H3 index must be an INTEGER or hexadecimal TEXT
select * from h3_grid_disk('8928308280fffff', 'x') -- expect: h3_grid_disk: expected an integer argument
select * from h3_grid_disk('8928308280fffff', 100000) -- expect: h3_grid_disk: not enough memory for the rows
select * from h3_grid_disk_distances('8928308280fffff', -1) -- expect: h3_grid_disk_distances: Argument was outside of acceptable range
select * from h3_grid_disk_distances('80fffffffffffff', 1) -- expect: h3_grid_disk_distances: Cell argument was not valid
select * from h3_grid_disk_distances(1.5, 1) -- expect: h3_grid_disk_distances: H3 index must be an INTEGER or hexadecimal TEXT
select * from h3_grid_disk_distances('8928308280fffff', 'x') -- expect: h3_grid_disk_distances: expected an integer argument
select * from h3_grid_disk_distances('8928308280fffff', 100000) -- expect: h3_grid_disk_distances: not enough memory for the rows
select * from h3_grid_ring('8928308280fffff', -1) -- expect: h3_grid_ring: Argument was outside of acceptable range
select * from h3_grid_ring('80fffffffffffff', 1) -- expect: h3_grid_ring: Cell argument was not valid
select * from h3_grid_ring('8928308280fffff', 2147483647) -- expect: h3_grid_ring: not enough memory for the rows
-- H3 computes a grid disk in memory that it allocates itself when the fast way
-- of finding the ring fails, as it does for an index that is not valid. That
-- memory comes from SQLite, which cannot allocate this much. Found by fuzzing.
select * from h3_grid_ring(-53, 29743) -- expect: h3_grid_ring: not enough memory
select * from h3_grid_path_cells('8928308280fffff', '872830828ffffff') -- expect: h3_grid_path_cells: Cell arguments had incompatible resolutions
select * from h3_grid_path_cells('8928308280fffff', '89754e64993ffff') -- expect: h3_grid_path_cells: The operation failed but a more specific error is not available
-- The distance between these cells is known, 81, but the path is not: it fails after the rows are allocated. The pair is from the tests of H3.
select * from h3_grid_path_cells('8411b61ffffffff', '84016d3ffffffff') -- expect: h3_grid_path_cells: The operation failed but a more specific error is not available
select * from h3_grid_path_cells(1.5, '8928308280fffff') -- expect: h3_grid_path_cells: H3 index must be an INTEGER or hexadecimal TEXT
select * from h3_grid_path_cells('8928308280fffff', 1.5) -- expect: h3_grid_path_cells: H3 index must be an INTEGER or hexadecimal TEXT
