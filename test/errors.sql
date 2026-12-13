-- Statements that must fail, and text that the error message must contain.
-- Run by run_error_tests.cmake, which describes the format: one statement per
-- line, followed by `-- expect:`. A line that is neither that nor a comment
-- fails the run.

-- Errors reported by H3
select h3_latlng_to_cell(0, 0, 16) -- expect: h3_latlng_to_cell: Resolution argument was outside of acceptable range
select h3_latlng_to_cell(0, 0, -1) -- expect: h3_latlng_to_cell: Resolution argument was outside of acceptable range
select h3_latlng_to_cell(1e999, 0, 0) -- expect: h3_latlng_to_cell: Latitude or longitude arguments were outside of acceptable range
select h3_cell_to_lat(0x80fffffffffffff) -- expect: h3_cell_to_lat: Cell argument was not valid
select h3_cell_to_lng(0x80fffffffffffff) -- expect: h3_cell_to_lng: Cell argument was not valid
select h3_cell_to_parent(0x8928308280fffff, 12) -- expect: h3_cell_to_parent: Cell arguments had incompatible resolutions
select h3_cell_to_parent(0x8075fffffffffff) -- expect: h3_cell_to_parent: Resolution argument was outside of acceptable range

-- H3 index arguments
select h3_get_resolution('not an index') -- expect: h3_get_resolution: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_resolution('') -- expect: h3_get_resolution: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_resolution('8928308280fffff00') -- expect: h3_get_resolution: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_resolution('8928308280fffff ') -- expect: h3_get_resolution: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_resolution('0x8928308280fffff') -- expect: h3_get_resolution: H3 index text must be 1 to 16 hexadecimal digits
select h3_string_to_h3('8928308280ffffg') -- expect: h3_string_to_h3: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_resolution(1.5) -- expect: h3_get_resolution: H3 index must be an INTEGER or hexadecimal TEXT
select h3_h3_to_string(x'08') -- expect: h3_h3_to_string: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_lat(1.5) -- expect: h3_cell_to_lat: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_lng('/') -- expect: h3_cell_to_lng: H3 index text must be 1 to 16 hexadecimal digits
select h3_cell_to_parent(':') -- expect: h3_cell_to_parent: H3 index text must be 1 to 16 hexadecimal digits
select h3_get_base_cell_number('@') -- expect: h3_get_base_cell_number: H3 index text must be 1 to 16 hexadecimal digits
select h3_is_res_class_iii('G') -- expect: h3_is_res_class_iii: H3 index text must be 1 to 16 hexadecimal digits
select h3_is_pentagon('`') -- expect: h3_is_pentagon: H3 index text must be 1 to 16 hexadecimal digits

-- Integer arguments
select h3_latlng_to_cell(0, 0, 1.5) -- expect: h3_latlng_to_cell: expected an integer argument
select h3_latlng_to_cell(0, 0, 'nine') -- expect: h3_latlng_to_cell: expected an integer argument
select h3_latlng_to_cell(0, 0, 2147483648) -- expect: h3_latlng_to_cell: integer argument is out of range
select h3_cell_to_parent(0x8928308280fffff, -2147483649) -- expect: h3_cell_to_parent: integer argument is out of range
select h3_cell_to_parent(0x8928308280fffff, x'03') -- expect: h3_cell_to_parent: expected an integer argument

-- Numeric arguments
select h3_latlng_to_cell('north', 0, 0) -- expect: h3_latlng_to_cell: expected a numeric argument
select h3_latlng_to_cell(0, x'00', 0) -- expect: h3_latlng_to_cell: expected a numeric argument

-- Inspection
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
select h3_cell_to_boundary_wkt(1.5) -- expect: h3_cell_to_boundary_wkt: H3 index must be an INTEGER or hexadecimal TEXT

-- Hierarchy
select h3_cell_to_center_child('8928308280fffff', 8) -- expect: h3_cell_to_center_child: Resolution argument was outside of acceptable range
select h3_cell_to_center_child(h3_latlng_to_cell(0, 0, 15)) -- expect: h3_cell_to_center_child: Resolution argument was outside of acceptable range
select h3_cell_to_center_child(1.5) -- expect: h3_cell_to_center_child: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_center_child('8928308280fffff', 'x') -- expect: h3_cell_to_center_child: expected an integer argument
select h3_cell_to_children_size('8928308280fffff', 8) -- expect: h3_cell_to_children_size: Resolution argument was outside of acceptable range
select h3_cell_to_children_size(1.5) -- expect: h3_cell_to_children_size: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_children_size('8928308280fffff', 'x') -- expect: h3_cell_to_children_size: expected an integer argument
select h3_cell_to_child_pos('8928308280fffff', 10) -- expect: h3_cell_to_child_pos: Cell arguments had incompatible resolutions
select h3_cell_to_child_pos(1.5, 7) -- expect: h3_cell_to_child_pos: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cell_to_child_pos('8928308280fffff', 'x') -- expect: h3_cell_to_child_pos: expected an integer argument
select h3_child_pos_to_cell(49, '872830828ffffff', 9) -- expect: h3_child_pos_to_cell: Argument was outside of acceptable range
select h3_child_pos_to_cell('x', '872830828ffffff', 9) -- expect: h3_child_pos_to_cell: expected an integer argument
select h3_child_pos_to_cell(1.5, '872830828ffffff', 9) -- expect: h3_child_pos_to_cell: expected an integer argument
select h3_child_pos_to_cell(3, 1.5, 9) -- expect: h3_child_pos_to_cell: H3 index must be an INTEGER or hexadecimal TEXT
select h3_child_pos_to_cell(3, '872830828ffffff', 'x') -- expect: h3_child_pos_to_cell: expected an integer argument

-- Traversal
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

-- Directed edges
select h3_cells_to_directed_edge('8928308280fffff', '8928308280fffff') -- expect: h3_cells_to_directed_edge: Cell arguments were not neighbors
select h3_cells_to_directed_edge(1.5, '8928308280bffff') -- expect: h3_cells_to_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cells_to_directed_edge('8928308280fffff', 1.5) -- expect: h3_cells_to_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_get_directed_edge_origin('8928308280fffff') -- expect: h3_get_directed_edge_origin: Directed edge argument was not valid
select h3_get_directed_edge_destination('8928308280fffff') -- expect: h3_get_directed_edge_destination: Directed edge argument was not valid
select h3_reverse_directed_edge('8928308280fffff') -- expect: h3_reverse_directed_edge: Directed edge argument was not valid
select h3_reverse_directed_edge(1.5) -- expect: h3_reverse_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_directed_edge_to_boundary_wkt('8928308280fffff') -- expect: h3_directed_edge_to_boundary_wkt: Directed edge argument was not valid
select h3_directed_edge_to_boundary_geojson('8928308280fffff') -- expect: h3_directed_edge_to_boundary_geojson: Directed edge argument was not valid

-- Vertexes
select h3_cell_to_vertex('8928308280fffff', 6) -- expect: h3_cell_to_vertex: Argument was outside of acceptable range
select h3_cell_to_vertex('8928308280fffff', 'x') -- expect: h3_cell_to_vertex: expected an integer argument
select h3_vertex_to_lat('20ffffffffffffff') -- expect: h3_vertex_to_lat: Cell argument was not valid
select h3_vertex_to_lng('20ffffffffffffff') -- expect: h3_vertex_to_lng: Cell argument was not valid

-- Measurement
select h3_cell_area('80fffffffffffff', 'km2') -- expect: h3_cell_area: Cell argument was not valid
select h3_cell_area('8928308280fffff', 'km') -- expect: h3_cell_area: unit must be 'km2', 'm2' or 'rads2'
select h3_cell_area('8928308280fffff', 2) -- expect: h3_cell_area: unit must be 'km2', 'm2' or 'rads2'
select h3_cell_area(1.5, 'km2') -- expect: h3_cell_area: H3 index must be an INTEGER or hexadecimal TEXT
select h3_edge_length('8928308280fffff', 'km') -- expect: h3_edge_length: Directed edge argument was not valid
select h3_edge_length('16928308280fffff', 'KM') -- expect: h3_edge_length: unit must be 'km', 'm' or 'rads'
select h3_get_hexagon_area_avg(16, 'km2') -- expect: h3_get_hexagon_area_avg: Resolution argument was outside of acceptable range
select h3_get_hexagon_area_avg(9, 'rads2') -- expect: h3_get_hexagon_area_avg: unit must be 'km2' or 'm2'
select h3_get_hexagon_area_avg('x', 'km2') -- expect: h3_get_hexagon_area_avg: expected an integer argument
select h3_get_hexagon_edge_length_avg(16, 'km') -- expect: h3_get_hexagon_edge_length_avg: Resolution argument was outside of acceptable range
select h3_get_hexagon_edge_length_avg(9, 'rads') -- expect: h3_get_hexagon_edge_length_avg: unit must be 'km' or 'm'
select h3_great_circle_distance(0, 0, 0, 90, 'miles') -- expect: h3_great_circle_distance: unit must be 'km', 'm' or 'rads'
select h3_great_circle_distance(0, 0, 'x', 90, 'km') -- expect: h3_great_circle_distance: expected a numeric argument

-- Miscellaneous
select h3_get_num_cells(16) -- expect: h3_get_num_cells: Resolution argument was outside of acceptable range
select h3_get_num_cells('x') -- expect: h3_get_num_cells: expected an integer argument
select h3_degs_to_rads('x') -- expect: h3_degs_to_rads: expected a numeric argument
select h3_rads_to_degs('x') -- expect: h3_rads_to_degs: expected a numeric argument

-- _string variants
select h3_latlng_to_cell_string(0, 0, 16) -- expect: h3_latlng_to_cell_string: Resolution argument was outside of acceptable range
select h3_latlng_to_cell_string('north', 0, 0) -- expect: h3_latlng_to_cell_string: expected a numeric argument
select h3_construct_cell_string(0) -- expect: h3_construct_cell_string: expected a resolution, a base cell number and one digit for each resolution
select h3_construct_cell_string(0, 122) -- expect: h3_construct_cell_string: Base cell number was outside of acceptable range
select h3_construct_cell_string(2, 0, 1) -- expect: h3_construct_cell_string: expected one digit for each resolution

-- Loading

-- Functions cannot be replaced while a statement is running, so loading the
-- extension again from a statement fails.
select load_extension('./libh3ext') -- expect: error during initialization
