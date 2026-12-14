-- Indexing functions.
--
-- See setup.sql for how these tests are written and run.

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

-- Boundaries. An edge of this cell is used by the tests in directedEdges.sql.
insert into results values
  ('cell_to_boundary_wkt', h3_cell_to_boundary_wkt('8928308280fffff'), 'POLYGON((-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934))'),
  ('cell_to_boundary_geojson', h3_cell_to_boundary_geojson('8928308280fffff'), '{"type":"Polygon","coordinates":[[[-122.417199718417,37.7751977828934],[-122.416128357793,37.7768804484023],[-122.417387976176,37.7783850049309],[-122.419718954148,37.7782068726224],[-122.420790245419,37.7765242069932],[-122.419530628073,37.7750196737926],[-122.417199718417,37.7751977828934]]]}'),
  ('cell_to_boundary_geojson is json', json_extract(json_object('geometry', h3_cell_to_boundary_geojson('8928308280fffff')), '$.geometry.type'), 'Polygon'),
  ('cell_to_boundary_geojson ring is closed', json_array_length(h3_cell_to_boundary_geojson('8928308280fffff'), '$.coordinates[0]'), 7),
  ('cell_to_boundary_geojson pentagon', json_array_length(h3_cell_to_boundary_geojson('8009fffffffffff'), '$.coordinates[0]'), 6),
  ('cell_to_boundary_geojson distorted pentagon', json_array_length(h3_cell_to_boundary_geojson('81083ffffffffff'), '$.coordinates[0]'), 11),
  ('cell_to_boundary_wkt null', h3_cell_to_boundary_wkt(null), null),
  ('cell_to_boundary_geojson null', h3_cell_to_boundary_geojson(null), null);

-- Binary boundaries. The low bits of a coordinate can differ between
-- platforms, so these check the structure and the high bytes of the first
-- point. A point is 16 bytes, and the points of the WKB polygon start at byte
-- 14.
insert into results values
  ('cell_to_boundary_wkb type', typeof(h3_cell_to_boundary_wkb('8928308280fffff')), 'blob'),
  ('cell_to_boundary_wkb header', hex(substr(h3_cell_to_boundary_wkb('8928308280fffff'), 1, 13)), '01030000000100000007000000'),
  ('cell_to_boundary_wkb length', length(h3_cell_to_boundary_wkb('8928308280fffff')), 125),
  ('cell_to_boundary_wkb first lng', hex(substr(h3_cell_to_boundary_wkb('8928308280fffff'), 16, 6)), '7266B39A5EC0'),
  ('cell_to_boundary_wkb first lat', hex(substr(h3_cell_to_boundary_wkb('8928308280fffff'), 24, 6)), '52AE39E34240'),
  ('cell_to_boundary_wkb ring is closed', substr(h3_cell_to_boundary_wkb('8928308280fffff'), 14, 16) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 110, 16), 1),
  ('cell_to_boundary_wkb integer index', h3_cell_to_boundary_wkb(0x8928308280fffff) = h3_cell_to_boundary_wkb('8928308280fffff'), 1),
  ('cell_to_boundary_wkb pentagon', length(h3_cell_to_boundary_wkb('8009fffffffffff')), 109),
  ('cell_to_boundary_wkb distorted pentagon', length(h3_cell_to_boundary_wkb('81083ffffffffff')), 189),
  ('cell_to_boundary_wkb null', h3_cell_to_boundary_wkb(null), null);
