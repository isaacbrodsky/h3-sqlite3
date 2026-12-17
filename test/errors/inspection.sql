-- Inspection functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_get_index_digit('8928308280fffff', 16) -- expect: h3_get_index_digit: Resolution argument was outside of acceptable range
select h3_get_index_digit(1.5, 1) -- expect: h3_get_index_digit: H3 index must be an INTEGER or hexadecimal TEXT
select h3_get_index_digit('8928308280fffff', 'x') -- expect: h3_get_index_digit: expected an integer argument
select h3_construct_cell() -- expect: h3_construct_cell: expected a resolution, a base cell number and one digit for each resolution
select h3_construct_cell(0) -- expect: h3_construct_cell: expected a resolution, a base cell number and one digit for each resolution
select h3_construct_cell(16, 0) -- expect: h3_construct_cell: Resolution argument was outside of acceptable range
select h3_construct_cell(-1, 0) -- expect: h3_construct_cell: Resolution argument was outside of acceptable range
select h3_construct_cell(2, 0, 1) -- expect: h3_construct_cell: expected one digit for each resolution
select h3_construct_cell(1, 0, 1, 1) -- expect: h3_construct_cell: expected one digit for each resolution
select h3_construct_cell(0, 122) -- expect: h3_construct_cell: Base cell number was outside of acceptable range
select h3_construct_cell(1, 0, 7) -- expect: h3_construct_cell: Child digits invalid
select h3_construct_cell(1, 4, 1) -- expect: h3_construct_cell: Deleted subsequence indicates invalid index
select h3_construct_cell('x', 0) -- expect: h3_construct_cell: expected an integer argument
select h3_construct_cell(0, 'x') -- expect: h3_construct_cell: expected an integer argument
select h3_construct_cell(1, 0, 'x') -- expect: h3_construct_cell: expected an integer argument
select h3_max_face_count(1.5) -- expect: h3_max_face_count: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_boundary_wkt('80fffffffffffff') -- expect: h3_cell_to_boundary_wkt: Cell argument was not valid
select h3_cell_to_boundary_geojson('80fffffffffffff') -- expect: h3_cell_to_boundary_geojson: Cell argument was not valid
select h3_cell_to_boundary_wkb('80fffffffffffff') -- expect: h3_cell_to_boundary_wkb: Cell argument was not valid
select h3_cell_to_boundary_spatialite('80fffffffffffff') -- expect: h3_cell_to_boundary_spatialite: Cell argument was not valid
select h3_cell_to_boundary_gpkg('80fffffffffffff') -- expect: h3_cell_to_boundary_gpkg: Cell argument was not valid
select h3_cell_to_boundary_wkt(1.5) -- expect: h3_cell_to_boundary_wkt: H3 index must be an INTEGER or hexadecimal TEXT

-- Functions that give several rows
select * from h3_get_icosahedron_faces('80fffffffffffff') -- expect: h3_get_icosahedron_faces: Cell argument was not valid
select * from h3_get_icosahedron_faces(1.5) -- expect: h3_get_icosahedron_faces: H3 index must be an INTEGER or hexadecimal TEXT
