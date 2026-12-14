-- The `_string` variants of functions that create an index: statements that
-- must fail.
--
-- See ../run_error_tests.cmake for the format.

-- _string variants
select h3_latlng_to_cell_string(0, 0, 16) -- expect: h3_latlng_to_cell_string: Resolution argument was outside of acceptable range
select h3_latlng_to_cell_string('north', 0, 0) -- expect: h3_latlng_to_cell_string: expected a numeric argument
select h3_construct_cell_string(0) -- expect: h3_construct_cell_string: expected a resolution, a base cell number and one digit for each resolution
select h3_construct_cell_string(0, 122) -- expect: h3_construct_cell_string: Base cell number was outside of acceptable range
select h3_construct_cell_string(2, 0, 1) -- expect: h3_construct_cell_string: expected one digit for each resolution
