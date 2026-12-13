-- Calling table-valued functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

-- Arguments of table-valued functions
select * from h3_grid_disk -- expect: h3_grid_disk: expected 2 arguments
select * from h3_grid_disk('8928308280fffff') -- expect: h3_grid_disk: expected 2 arguments
select * from h3_grid_disk where k = 1 -- expect: h3_grid_disk: expected 2 arguments
select * from h3_grid_disk where origin > 1 and k = 1 -- expect: h3_grid_disk: expected 2 arguments
select * from h3_cell_to_children -- expect: h3_cell_to_children: expected 1 argument
select * from h3_grid_disk('8928308280fffff', 1, 2) -- expect: too many arguments on h3_grid_disk
