-- Miscellaneous functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_get_num_cells(16) -- expect: h3_get_num_cells: Resolution argument was outside of acceptable range
select h3_get_num_cells('x') -- expect: h3_get_num_cells: expected an integer argument
select h3_degs_to_rads('x') -- expect: h3_degs_to_rads: expected a numeric argument
select h3_rads_to_degs('x') -- expect: h3_rads_to_degs: expected a numeric argument
