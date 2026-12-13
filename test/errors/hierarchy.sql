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
