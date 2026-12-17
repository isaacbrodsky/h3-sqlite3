-- Statements that must fail because of an argument: errors reported by H3,
-- and arguments of the wrong type or out of range.
--
-- See ../run_error_tests.cmake for the format.

-- Errors reported by H3
select h3_latlng_to_cell(0, 0, 16) -- expect: h3_latlng_to_cell: Resolution argument was outside of acceptable range
select h3_latlng_to_cell(0, 0, -1) -- expect: h3_latlng_to_cell: Resolution argument was outside of acceptable range
select h3_latlng_to_cell(1e999, 0, 0) -- expect: h3_latlng_to_cell: Latitude or longitude arguments were outside of acceptable range
select h3_cell_to_lat(0x80fffffffffffff) -- expect: h3_cell_to_lat: Cell argument was not valid
select h3_cell_to_lng(0x80fffffffffffff) -- expect: h3_cell_to_lng: Cell argument was not valid
select h3_cell_to_latlng_wkt(0x80fffffffffffff) -- expect: h3_cell_to_latlng_wkt: Cell argument was not valid
select h3_cell_to_latlng_geojson(0x80fffffffffffff) -- expect: h3_cell_to_latlng_geojson: Cell argument was not valid
select h3_cell_to_latlng_wkb(0x80fffffffffffff) -- expect: h3_cell_to_latlng_wkb: Cell argument was not valid
select h3_cell_to_latlng_spatialite(0x80fffffffffffff) -- expect: h3_cell_to_latlng_spatialite: Cell argument was not valid
select h3_cell_to_latlng_gpkg(0x80fffffffffffff) -- expect: h3_cell_to_latlng_gpkg: Cell argument was not valid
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
