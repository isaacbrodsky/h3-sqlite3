-- Hierarchy functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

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

-- Hierarchy functions that give several rows
select * from h3_cell_to_children('8928308280fffff', 8) -- expect: h3_cell_to_children: Resolution argument was outside of acceptable range
select * from h3_cell_to_children('8928308280fffff', 16) -- expect: h3_cell_to_children: Resolution argument was outside of acceptable range
select * from h3_cell_to_children(1.5) -- expect: h3_cell_to_children: H3 index must be an INTEGER or hexadecimal TEXT
select * from h3_cell_to_children('8928308280fffff', 'x') -- expect: h3_cell_to_children: expected an integer argument
select * from h3_cell_to_children('8009fffffffffff', 15) -- expect: h3_cell_to_children: not enough memory for the rows

-- Sets of cells
select * from h3_compact_cells('not json') -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells('{"a":"8928308280fffff"}') -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells('"8928308280fffff"') -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells(0x8928308280fffff) -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells('8928308280fffff') -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells(json_array(null)) -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells(json_array(1.5)) -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells(json_array('not an index')) -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells(json_array(json_array('8928308280fffff'))) -- expect: h3_compact_cells: expected a JSON array of H3 indexes
select * from h3_compact_cells((select json_group_array(cell) from (select cell from h3_cell_to_children('8928308280fffff') union all select cell from h3_cell_to_children('8928308280fffff')))) -- expect: h3_compact_cells: Duplicate input
select * from h3_uncompact_cells(json_array('8928308280fffff'), 8) -- expect: h3_uncompact_cells: Cell arguments had incompatible resolutions
select * from h3_uncompact_cells(json_array('8928308280fffff'), 'x') -- expect: h3_uncompact_cells: expected an integer argument
select * from h3_uncompact_cells('not json', 10) -- expect: h3_uncompact_cells: expected a JSON array of H3 indexes
select * from h3_uncompact_cells(json_array('8009fffffffffff'), 15) -- expect: h3_uncompact_cells: not enough memory for the rows
-- So many rows that their size in bytes does not fit in 64 bits: 250000 cells of resolution 0 have more than 2^60 children at resolution 15
select * from h3_uncompact_cells((with recursive c(n) as (select 1 union all select n + 1 from c where n < 250000) select json_group_array('8001fffffffffff') from c), 15) -- expect: h3_uncompact_cells: not enough memory for the rows
