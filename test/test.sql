-- Tests for h3-sqlite3. Run with `ctest`, or from the directory containing the
-- built extension:
--
--   sqlite3 -bail < test/test.sql
--
-- Statements that are expected to fail are in errors.sql.
--
-- SQLite's math functions, such as pi(), are a build option that some
-- sqlite3 shells are built without, so the tests do not use them.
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
  ('text index from a column', (select h3_cell_to_parent(c, 8) from (select cast('8928308280fffff' as text) as c)), '8828308281fffff'),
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

-- Boundaries. An edge of this cell is used by the directed edge tests below.
insert into results values
  ('cell_to_boundary_wkt', h3_cell_to_boundary_wkt('8928308280fffff'), 'POLYGON((-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934))'),
  ('cell_to_boundary_geojson', h3_cell_to_boundary_geojson('8928308280fffff'), '{"type":"Polygon","coordinates":[[[-122.417199718417,37.7751977828934],[-122.416128357793,37.7768804484023],[-122.417387976176,37.7783850049309],[-122.419718954148,37.7782068726224],[-122.420790245419,37.7765242069932],[-122.419530628073,37.7750196737926],[-122.417199718417,37.7751977828934]]]}'),
  ('cell_to_boundary_geojson is json', json_extract(json_object('geometry', h3_cell_to_boundary_geojson('8928308280fffff')), '$.geometry.type'), 'Polygon'),
  ('cell_to_boundary_geojson ring is closed', json_array_length(h3_cell_to_boundary_geojson('8928308280fffff'), '$.coordinates[0]'), 7),
  ('cell_to_boundary_geojson pentagon', json_array_length(h3_cell_to_boundary_geojson('8009fffffffffff'), '$.coordinates[0]'), 6),
  ('cell_to_boundary_geojson distorted pentagon', json_array_length(h3_cell_to_boundary_geojson('81083ffffffffff'), '$.coordinates[0]'), 11),
  ('cell_to_boundary_wkt null', h3_cell_to_boundary_wkt(null), null),
  ('cell_to_boundary_geojson null', h3_cell_to_boundary_geojson(null), null);

-- Inspection
insert into results values
  ('is_valid_index cell', h3_is_valid_index('8928308280fffff'), 1),
  ('is_valid_index directed edge', h3_is_valid_index('16928308280fffff'), 1),
  ('is_valid_index vertex', h3_is_valid_index('229283082803ffff'), 1),
  ('is_valid_index zero', h3_is_valid_index(0), 0),
  ('is_valid_index not an index', h3_is_valid_index('not an index'), 0),
  ('is_valid_index null', h3_is_valid_index(null), null),
  ('get_index_digit', h3_get_index_digit('8928308280fffff', 2), 6),
  ('get_index_digit beyond resolution', h3_get_index_digit('8928308280fffff', 10), 7),
  ('get_index_digit null', h3_get_index_digit(null, 2), null),
  ('get_index_digit null res', h3_get_index_digit('8928308280fffff', null), null),
  ('construct_cell res 0', printf('%x', h3_construct_cell(0, 4)), '8009fffffffffff'),
  ('construct_cell res 3', printf('%x', h3_construct_cell(3, 20, 0, 6, 0)), '832830fffffffff'),
  ('construct_cell from digits', (
      select printf('%x', h3_construct_cell(9, h3_get_base_cell_number(c),
        h3_get_index_digit(c, 1), h3_get_index_digit(c, 2), h3_get_index_digit(c, 3),
        h3_get_index_digit(c, 4), h3_get_index_digit(c, 5), h3_get_index_digit(c, 6),
        h3_get_index_digit(c, 7), h3_get_index_digit(c, 8), h3_get_index_digit(c, 9)))
      from (select '8928308280fffff' as c)), '8928308280fffff'),
  ('construct_cell null res', h3_construct_cell(null, 4), null),
  ('construct_cell null base cell', h3_construct_cell(0, null), null),
  ('construct_cell null digit', h3_construct_cell(1, 4, null), null),
  ('max_face_count hexagon', h3_max_face_count('8928308280fffff'), 2),
  ('max_face_count pentagon', h3_max_face_count('8009fffffffffff'), 5),
  ('max_face_count null', h3_max_face_count(null), null);

-- Hierarchy
insert into results values
  ('cell_to_center_child', h3_cell_to_center_child('8928308280fffff', 12), '8c28308280c01ff'),
  ('cell_to_center_child inferred res', h3_cell_to_center_child('8928308280fffff'), '8a28308280c7fff'),
  ('cell_to_center_child null', h3_cell_to_center_child(null, 12), null),
  ('cell_to_center_child null res', h3_cell_to_center_child('8928308280fffff', null), null),
  ('cell_to_children_size', h3_cell_to_children_size('8928308280fffff', 12), 343),
  ('cell_to_children_size inferred res', h3_cell_to_children_size('8928308280fffff'), 7),
  ('cell_to_children_size pentagon', h3_cell_to_children_size('8009fffffffffff', 2), 41),
  ('cell_to_children_size null', h3_cell_to_children_size(null), null),
  ('cell_to_children_size null res', h3_cell_to_children_size('8928308280fffff', null), null),
  ('cell_to_child_pos', h3_cell_to_child_pos('8928308280fffff', 7), 3),
  ('cell_to_child_pos of center child', h3_cell_to_child_pos(h3_cell_to_center_child('8928308280fffff', 12), 9), 0),
  ('cell_to_child_pos null', h3_cell_to_child_pos(null, 7), null),
  ('cell_to_child_pos null res', h3_cell_to_child_pos('8928308280fffff', null), null),
  ('child_pos_to_cell', h3_child_pos_to_cell(3, '872830828ffffff', 9), '8928308280fffff'),
  ('child_pos_to_cell null pos', h3_child_pos_to_cell(null, '872830828ffffff', 9), null),
  ('child_pos_to_cell null parent', h3_child_pos_to_cell(3, null, 9), null),
  ('child_pos_to_cell null res', h3_child_pos_to_cell(3, '872830828ffffff', null), null);

-- Traversal
insert into results values
  ('grid_distance', h3_grid_distance('8928308280fffff', '8928308283bffff'), 1),
  ('grid_distance to self', h3_grid_distance('8928308280fffff', '8928308280fffff'), 0),
  ('grid_distance farther', h3_grid_distance(h3_latlng_to_cell(37.77, -122.41, 9), h3_latlng_to_cell(37.80, -122.27, 9)), 41),
  ('grid_distance null origin', h3_grid_distance(null, '8928308283bffff'), null),
  ('grid_distance null destination', h3_grid_distance('8928308280fffff', null), null),
  ('are_neighbor_cells', h3_are_neighbor_cells('8928308280fffff', '8928308280bffff'), 1),
  ('are_neighbor_cells self', h3_are_neighbor_cells('8928308280fffff', '8928308280fffff'), 0),
  ('are_neighbor_cells far', h3_are_neighbor_cells('8928308280fffff', h3_latlng_to_cell(0, 0, 9)), 0),
  ('are_neighbor_cells null origin', h3_are_neighbor_cells(null, '8928308280bffff'), null),
  ('are_neighbor_cells null destination', h3_are_neighbor_cells('8928308280fffff', null), null),
  ('cell_to_local_i', h3_cell_to_local_i('8928308280fffff', '8928308280bffff'), 1120),
  ('cell_to_local_j', h3_cell_to_local_j('8928308280fffff', '8928308280bffff'), 617),
  ('cell_to_local_i null', h3_cell_to_local_i('8928308280fffff', null), null),
  ('cell_to_local_j null', h3_cell_to_local_j(null, '8928308280bffff'), null),
  ('local_ij_to_cell', h3_local_ij_to_cell('8928308280fffff', 1120, 617), '8928308280bffff'),
  ('local_ij_to_cell null origin', h3_local_ij_to_cell(null, 1120, 617), null),
  ('local_ij_to_cell null i', h3_local_ij_to_cell('8928308280fffff', null, 617), null),
  ('local_ij_to_cell null j', h3_local_ij_to_cell('8928308280fffff', 1120, null), null);

-- Directed edges
insert into results values
  ('cells_to_directed_edge', h3_cells_to_directed_edge('8928308280fffff', '8928308280bffff'), '16928308280fffff'),
  ('cells_to_directed_edge null origin', h3_cells_to_directed_edge(null, '8928308280bffff'), null),
  ('cells_to_directed_edge null destination', h3_cells_to_directed_edge('8928308280fffff', null), null),
  ('is_valid_directed_edge', h3_is_valid_directed_edge('16928308280fffff'), 1),
  ('is_valid_directed_edge cell', h3_is_valid_directed_edge('8928308280fffff'), 0),
  ('is_valid_directed_edge null', h3_is_valid_directed_edge(null), null),
  ('get_directed_edge_origin', h3_get_directed_edge_origin('16928308280fffff'), '8928308280fffff'),
  ('get_directed_edge_origin null', h3_get_directed_edge_origin(null), null),
  ('get_directed_edge_destination', h3_get_directed_edge_destination('16928308280fffff'), '8928308280bffff'),
  ('get_directed_edge_destination null', h3_get_directed_edge_destination(null), null),
  ('reverse_directed_edge', h3_reverse_directed_edge('16928308280fffff'), '11928308280bffff'),
  ('reverse_directed_edge matches swapped cells', h3_reverse_directed_edge('16928308280fffff'), h3_cells_to_directed_edge('8928308280bffff', '8928308280fffff')),
  ('reverse_directed_edge twice', h3_reverse_directed_edge(h3_reverse_directed_edge('16928308280fffff')), '16928308280fffff'),
  ('reverse_directed_edge null', h3_reverse_directed_edge(null), null),
  ('directed_edge_to_boundary_wkt', h3_directed_edge_to_boundary_wkt('16928308280fffff'), 'LINESTRING(-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023)'),
  ('directed_edge_to_boundary_geojson', h3_directed_edge_to_boundary_geojson('16928308280fffff'), '{"type":"LineString","coordinates":[[-122.417199718417,37.7751977828934],[-122.416128357793,37.7768804484023]]}'),
  ('directed_edge_to_boundary_geojson is json', json_extract(json_object('geometry', h3_directed_edge_to_boundary_geojson('16928308280fffff')), '$.geometry.type'), 'LineString'),
  ('directed_edge_to_boundary_wkt null', h3_directed_edge_to_boundary_wkt(null), null),
  ('directed_edge_to_boundary_geojson null', h3_directed_edge_to_boundary_geojson(null), null);

-- Vertexes
insert into results values
  ('cell_to_vertex', h3_cell_to_vertex('8928308280fffff', 0), '229283082803ffff'),
  ('cell_to_vertex null', h3_cell_to_vertex(null, 0), null),
  ('cell_to_vertex null vertex number', h3_cell_to_vertex('8928308280fffff', null), null),
  ('vertex_to_lat', round(h3_vertex_to_lat('229283082803ffff'), 9), 37.775197783),
  ('vertex_to_lng', round(h3_vertex_to_lng('229283082803ffff'), 9), -122.417199718),
  ('vertex_to_lat null', h3_vertex_to_lat(null), null),
  ('vertex_to_lng null', h3_vertex_to_lng(null), null),
  ('is_valid_vertex', h3_is_valid_vertex('229283082803ffff'), 1),
  ('is_valid_vertex cell', h3_is_valid_vertex('8928308280fffff'), 0),
  ('is_valid_vertex null', h3_is_valid_vertex(null), null);

-- Measurement
insert into results values
  ('cell_area km2', round(h3_cell_area('8928308280fffff', 'km2'), 9), 0.109398189),
  ('cell_area m2', round(h3_cell_area('8928308280fffff', 'm2'), 3), 109398.189),
  ('cell_area rads2', printf('%.6e', h3_cell_area('8928308280fffff', 'rads2')), '2.695218e-09'),
  ('cell_area null', h3_cell_area(null, 'km2'), null),
  ('cell_area null unit', h3_cell_area('8928308280fffff', null), null),
  ('edge_length km', round(h3_edge_length('16928308280fffff', 'km'), 9), 0.209462075),
  ('edge_length m', round(h3_edge_length('16928308280fffff', 'm'), 6), 209.462075),
  ('edge_length rads', printf('%.6e', h3_edge_length('16928308280fffff', 'rads')), '3.287739e-05'),
  ('edge_length null', h3_edge_length(null, 'km'), null),
  ('edge_length null unit', h3_edge_length('16928308280fffff', null), null),
  ('get_hexagon_area_avg km2', round(h3_get_hexagon_area_avg(9, 'km2'), 9), 0.105332513),
  ('get_hexagon_area_avg m2', round(h3_get_hexagon_area_avg(9, 'm2'), 3), 105332.513),
  ('get_hexagon_area_avg null', h3_get_hexagon_area_avg(null, 'km2'), null),
  ('get_hexagon_area_avg null unit', h3_get_hexagon_area_avg(9, null), null),
  ('get_hexagon_edge_length_avg km', h3_get_hexagon_edge_length_avg(9, 'km'), 0.200786148),
  ('get_hexagon_edge_length_avg m', h3_get_hexagon_edge_length_avg(9, 'm'), 200.7861476),
  ('get_hexagon_edge_length_avg null', h3_get_hexagon_edge_length_avg(null, 'km'), null),
  ('get_hexagon_edge_length_avg null unit', h3_get_hexagon_edge_length_avg(9, null), null),
  ('great_circle_distance km', round(h3_great_circle_distance(0, 0, 0, 90, 'km'), 6), 10007.554678),
  ('great_circle_distance m', round(h3_great_circle_distance(0, 0, 0, 90, 'm'), 3), 10007554.678),
  ('great_circle_distance rads', round(h3_great_circle_distance(0, 0, 0, 90, 'rads'), 9), round(3.141592653589793 / 2, 9)),
  ('great_circle_distance null lat', h3_great_circle_distance(0, 0, null, 90, 'km'), null),
  ('great_circle_distance null unit', h3_great_circle_distance(0, 0, 0, 90, null), null);

-- Miscellaneous
insert into results values
  ('get_num_cells res 0', h3_get_num_cells(0), 122),
  ('get_num_cells res 15', h3_get_num_cells(15), 569707381193162),
  ('get_num_cells null', h3_get_num_cells(null), null),
  ('res0_cell_count', h3_res0_cell_count(), 122),
  ('pentagon_count', h3_pentagon_count(), 12),
  ('degs_to_rads', round(h3_degs_to_rads(180), 9), round(3.141592653589793, 9)),
  ('degs_to_rads null', h3_degs_to_rads(null), null),
  ('rads_to_degs', h3_rads_to_degs(3.141592653589793), 180.0),
  ('rads_to_degs null', h3_rads_to_degs(null), null);

-- An index is returned in the form it was given
insert into results values
  ('parent of integer', typeof(h3_cell_to_parent(0x8928308280fffff, 8)), 'integer'),
  ('parent of text', typeof(h3_cell_to_parent('8928308280fffff', 8)), 'text'),
  ('parent of integer value', h3_cell_to_parent(0x8928308280fffff, 8), 0x8828308281fffff),
  ('parent of text value', h3_cell_to_parent('8928308280fffff', 8), '8828308281fffff'),
  ('parent of text inferred res', h3_cell_to_parent('8928308280fffff'), '8828308281fffff'),
  ('text result is lower case', h3_cell_to_parent('8928308280FFFFF', 8), '8828308281fffff'),
  ('text result has no leading zero', h3_cell_to_parent('08928308280fffff', 8), '8828308281fffff'),
  ('center child of integer', h3_cell_to_center_child(0x8928308280fffff, 12), 0x8c28308280c01ff),
  ('center child of text', h3_cell_to_center_child('8928308280fffff', 12), '8c28308280c01ff'),
  ('child_pos_to_cell integer parent', h3_child_pos_to_cell(3, 0x872830828ffffff, 9), 0x8928308280fffff),
  ('child_pos_to_cell text parent', h3_child_pos_to_cell(3, '872830828ffffff', 9), '8928308280fffff'),
  ('local_ij_to_cell integer origin', h3_local_ij_to_cell(0x8928308280fffff, 1120, 617), 0x8928308280bffff),
  ('local_ij_to_cell text origin', h3_local_ij_to_cell('8928308280fffff', 1120, 617), '8928308280bffff'),
  ('directed edge of integers', h3_cells_to_directed_edge(0x8928308280fffff, 0x8928308280bffff), 0x16928308280fffff),
  ('directed edge of text', h3_cells_to_directed_edge('8928308280fffff', '8928308280bffff'), '16928308280fffff'),
  ('directed edge follows the first cell, text', h3_cells_to_directed_edge('8928308280fffff', 0x8928308280bffff), '16928308280fffff'),
  ('directed edge follows the first cell, integer', h3_cells_to_directed_edge(0x8928308280fffff, '8928308280bffff'), 0x16928308280fffff),
  ('edge origin of integer', h3_get_directed_edge_origin(0x16928308280fffff), 0x8928308280fffff),
  ('edge origin of text', h3_get_directed_edge_origin('16928308280fffff'), '8928308280fffff'),
  ('edge destination of integer', h3_get_directed_edge_destination(0x16928308280fffff), 0x8928308280bffff),
  ('edge destination of text', h3_get_directed_edge_destination('16928308280fffff'), '8928308280bffff'),
  ('reverse edge of integer', h3_reverse_directed_edge(0x16928308280fffff), 0x11928308280bffff),
  ('reverse edge of text', h3_reverse_directed_edge('16928308280fffff'), '11928308280bffff'),
  ('vertex of integer', h3_cell_to_vertex(0x8928308280fffff, 0), 0x229283082803ffff),
  ('vertex of text', h3_cell_to_vertex('8928308280fffff', 0), '229283082803ffff'),
  ('text results compare equal to a text column', (
      select count(*) from (select '8828308281fffff' as parent, '8928308280fffff' as cell)
      where h3_cell_to_parent(cell, 8) = parent), 1);

-- Functions that create an index return INTEGER, or TEXT with a _string suffix
insert into results values
  ('latlng_to_cell is integer', typeof(h3_latlng_to_cell(37.775938728915946, -122.41795063018799, 9)), 'integer'),
  ('latlng_to_cell_string', h3_latlng_to_cell_string(37.775938728915946, -122.41795063018799, 9), '8928308280fffff'),
  ('latlng_to_cell_string text numbers', h3_latlng_to_cell_string('37.775938728915946', '-122.41795063018799', '9'), '8928308280fffff'),
  ('latlng_to_cell_string null', h3_latlng_to_cell_string(null, 0, 0), null),
  ('construct_cell is integer', typeof(h3_construct_cell(0, 4)), 'integer'),
  ('construct_cell_string res 0', h3_construct_cell_string(0, 4), '8009fffffffffff'),
  ('construct_cell_string res 3', h3_construct_cell_string(3, 20, 0, 6, 0), '832830fffffffff'),
  ('construct_cell_string null', h3_construct_cell_string(null, 4), null),
  ('string_to_h3 of text is integer', typeof(h3_string_to_h3('8928308280fffff')), 'integer'),
  ('h3_to_string of integer is text', typeof(h3_h3_to_string(0x8928308280fffff)), 'text');

.mode list
select 'FAIL: ' || name || ': got ' || quote(actual) || ', expected ' || quote(expected)
  from results where actual is not expected;
select count(*) || ' tests, ' || sum(actual is not expected) || ' failed' from results;

create temp table all_tests (passed constraint all_tests_passed check (passed));
insert into all_tests select count(*) = 0 from results where actual is not expected;
