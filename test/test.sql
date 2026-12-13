-- Tests for h3-sqlite3. Run with `ctest`, or from the directory containing the
-- built extension:
--
--   sqlite3 -bail < test/test.sql
--
-- Statements that are expected to fail are in errors.sql.
--
-- Each test inserts a row of (name, actual, expected). A statement that fails
-- outright stops the run because of -bail. Mismatches are all listed at the
-- end, and the final statement fails if there were any.
.load ./libh3ext

create temp table results (name text not null, actual, expected);

-- latLngToCell, coordinates in degrees
insert into results values
  ('latlng_to_cell res 0', printf('%x', h3_latlng_to_cell(0, 0, 0)), '8075fffffffffff'),
  ('latlng_to_cell degrees', printf('%x', h3_latlng_to_cell(37.775938728915946, -122.41795063018799, 9)), '8928308280fffff'),
  ('latlng_to_cell integer args', printf('%x', h3_latlng_to_cell(40, -74, 5)), '852a13bbfffffff'),
  ('latlng_to_cell null lat', h3_latlng_to_cell(null, 0, 0), null),
  ('latlng_to_cell null lng', h3_latlng_to_cell(0, null, 0), null),
  ('latlng_to_cell null res', h3_latlng_to_cell(0, 0, null), null);

-- cellToLatLng, coordinates in degrees
insert into results values
  ('cell_to_lat', round(h3_cell_to_lat(0x8928308280fffff), 9), 37.776702349),
  ('cell_to_lng', round(h3_cell_to_lng(0x8928308280fffff), 9), -122.418459323),
  ('cell_to_lat null', h3_cell_to_lat(null), null),
  ('cell_to_lng null', h3_cell_to_lng(null), null);

-- cellToParent
insert into results values
  ('cell_to_parent', printf('%x', h3_cell_to_parent(0x8928308280fffff, 3)), '832830fffffffff'),
  ('cell_to_parent inferred res', printf('%x', h3_cell_to_parent(0x8928308280fffff)), '8828308281fffff'),
  ('cell_to_parent null', h3_cell_to_parent(null), null),
  ('cell_to_parent null res', h3_cell_to_parent(0x8928308280fffff, null), null);

-- Inspection
insert into results values
  ('get_resolution', h3_get_resolution(0x8928308280fffff), 9),
  ('get_resolution null', h3_get_resolution(null), null),
  ('get_base_cell_number', h3_get_base_cell_number(0x8928308280fffff), 20),
  ('get_base_cell_number null', h3_get_base_cell_number(null), null),
  ('h3_to_string', h3_h3_to_string(0x8928308280fffff), '8928308280fffff'),
  ('h3_to_string null', h3_h3_to_string(null), null),
  ('string_to_h3', h3_string_to_h3('8928308280fffff'), 0x8928308280fffff),
  ('string_to_h3 null', h3_string_to_h3(null), null),
  ('is_valid_cell', h3_is_valid_cell(0x8928308280fffff), 1),
  ('is_valid_cell zero', h3_is_valid_cell(0), 0),
  ('is_valid_cell null', h3_is_valid_cell(null), null),
  ('is_res_class_iii res 9', h3_is_res_class_iii(0x8928308280fffff), 1),
  ('is_res_class_iii res 8', h3_is_res_class_iii(0x8828308281fffff), 0),
  ('is_res_class_iii null', h3_is_res_class_iii(null), null),
  ('is_pentagon hexagon', h3_is_pentagon(0x8928308280fffff), 0),
  ('is_pentagon pentagon', h3_is_pentagon(0x8009fffffffffff), 1),
  ('is_pentagon null', h3_is_pentagon(null), null);

-- H3 indexes as hexadecimal text
insert into results values
  ('text index', h3_get_resolution('8928308280fffff'), 9),
  ('text index upper case', h3_get_resolution('8928308280FFFFF'), 9),
  ('text index 16 digits', h3_string_to_h3('08928308280fffff'), 0x8928308280fffff),
  ('text index from a column', (select h3_cell_to_parent(c, 8) from (select cast('8928308280fffff' as text) as c)), 0x8828308281fffff),
  ('string_to_h3 passes integers through', h3_string_to_h3(0x8928308280fffff), 0x8928308280fffff),
  ('h3_to_string lower cases text', h3_h3_to_string('8928308280FFFFF'), '8928308280fffff'),
  ('cell_to_lat text', round(h3_cell_to_lat('8928308280fffff'), 9), 37.776702349),
  ('is_valid_cell text', h3_is_valid_cell('8928308280fffff'), 1),
  ('is_valid_cell not an index', h3_is_valid_cell('not an index'), 0),
  ('is_valid_cell real', h3_is_valid_cell(1.5), 0),
  ('is_valid_cell blob', h3_is_valid_cell(x'08'), 0);

-- Numbers given as text
insert into results values
  ('latlng_to_cell text numbers', printf('%x', h3_latlng_to_cell('37.775938728915946', '-122.41795063018799', '9')), '8928308280fffff');

.mode list
select 'FAIL: ' || name || ': got ' || quote(actual) || ', expected ' || quote(expected)
  from results where actual is not expected;
select count(*) || ' tests, ' || sum(actual is not expected) || ' failed' from results;

create temp table all_tests (passed constraint all_tests_passed check (passed));
insert into all_tests select count(*) = 0 from results where actual is not expected;
