-- Miscellaneous functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_get_num_cells(16) -- expect: h3_get_num_cells: Resolution argument was outside of acceptable range
select h3_get_num_cells('x') -- expect: h3_get_num_cells: expected an integer argument
select h3_degs_to_rads('x') -- expect: h3_degs_to_rads: expected a numeric argument
select h3_rads_to_degs('x') -- expect: h3_rads_to_degs: expected a numeric argument
select h3_version(1) -- expect: wrong number of arguments to function h3_version()

-- Functions that give several rows
select * from h3_get_res0_cells(1) -- expect: too many arguments on h3_get_res0_cells
select * from h3_get_pentagons(16) -- expect: h3_get_pentagons: Resolution argument was outside of acceptable range
select * from h3_get_pentagons('x') -- expect: h3_get_pentagons: expected an integer argument
select * from h3_get_pentagons_string(16) -- expect: h3_get_pentagons_string: Resolution argument was outside of acceptable range
select * from h3_get_pentagons -- expect: h3_get_pentagons: expected 1 argument
