-- Measurement functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_cell_area('80fffffffffffff', 'km2') -- expect: h3_cell_area: Cell argument was not valid
select h3_cell_area('8928308280fffff', 'km') -- expect: h3_cell_area: unit must be 'km^2', 'm^2' or 'rads^2'
select h3_cell_area('8928308280fffff', 2) -- expect: h3_cell_area: unit must be 'km^2', 'm^2' or 'rads^2'
select h3_cell_area(1.5, 'km2') -- expect: h3_cell_area: H3 index must be an INTEGER or hexadecimal TEXT
select h3_edge_length('8928308280fffff', 'km') -- expect: h3_edge_length: Directed edge argument was not valid
select h3_edge_length('16928308280fffff', 'KM') -- expect: h3_edge_length: unit must be 'km', 'm' or 'rads'
select h3_edge_length('16928308280fffff', 'km^2') -- expect: h3_edge_length: unit must be 'km', 'm' or 'rads'
select h3_get_hexagon_area_avg(16, 'km2') -- expect: h3_get_hexagon_area_avg: Resolution argument was outside of acceptable range
select h3_get_hexagon_area_avg(9, 'rads2') -- expect: h3_get_hexagon_area_avg: unit must be 'km^2' or 'm^2'
select h3_get_hexagon_area_avg(9, 'rads^2') -- expect: h3_get_hexagon_area_avg: unit must be 'km^2' or 'm^2'
select h3_get_hexagon_area_avg('x', 'km2') -- expect: h3_get_hexagon_area_avg: expected an integer argument
select h3_get_hexagon_edge_length_avg(16, 'km') -- expect: h3_get_hexagon_edge_length_avg: Resolution argument was outside of acceptable range
select h3_get_hexagon_edge_length_avg(9, 'rads') -- expect: h3_get_hexagon_edge_length_avg: unit must be 'km' or 'm'
select h3_great_circle_distance(0, 0, 0, 90, 'miles') -- expect: h3_great_circle_distance: unit must be 'km', 'm' or 'rads'
select h3_great_circle_distance(0, 0, 'x', 90, 'km') -- expect: h3_great_circle_distance: expected a numeric argument
