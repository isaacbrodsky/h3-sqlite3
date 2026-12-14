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

-- The center of a cell as a point, in each geometry format. The binary ones
-- are checked as the binary boundaries are, below. The coordinates of the WKB
-- point start at byte 6. The SpatiaLite geometry at byte 44 is the WKB from
-- byte 6, and a GeoPackage point is a header of 8 bytes and then the WKB.
insert into results values
  ('cell_to_latlng_wkt', h3_cell_to_latlng_wkt('8928308280fffff'), 'POINT(-122.418459323183 37.7767023494357)'),
  ('cell_to_latlng_wkt agrees with lat and lng', h3_cell_to_latlng_wkt('8928308280fffff') = printf('POINT(%!.15g %!.15g)', h3_cell_to_lng('8928308280fffff'), h3_cell_to_lat('8928308280fffff')), 1),
  ('cell_to_latlng_geojson', h3_cell_to_latlng_geojson('8928308280fffff'), '{"type":"Point","coordinates":[-122.418459323183,37.7767023494357]}'),
  ('cell_to_latlng_geojson is json', json_extract(json_object('geometry', h3_cell_to_latlng_geojson('8928308280fffff')), '$.geometry.type'), 'Point'),
  ('cell_to_latlng_wkb type', typeof(h3_cell_to_latlng_wkb('8928308280fffff')), 'blob'),
  ('cell_to_latlng_wkb header', hex(substr(h3_cell_to_latlng_wkb('8928308280fffff'), 1, 5)), '0101000000'),
  ('cell_to_latlng_wkb length', length(h3_cell_to_latlng_wkb('8928308280fffff')), 21),
  ('cell_to_latlng_wkb lng', hex(substr(h3_cell_to_latlng_wkb('8928308280fffff'), 8, 6)), '9C09C89A5EC0'),
  ('cell_to_latlng_wkb lat', hex(substr(h3_cell_to_latlng_wkb('8928308280fffff'), 16, 6)), '8AFB6AE34240'),
  ('cell_to_latlng_spatialite start and srid', hex(substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 1, 6)), '0001E6100000'),
  ('cell_to_latlng_spatialite geometry header', hex(substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 39, 5)), '7C01000000'),
  ('cell_to_latlng_spatialite end', hex(substr(h3_cell_to_latlng_spatialite('8928308280fffff'), -1)), 'FE'),
  ('cell_to_latlng_spatialite length', length(h3_cell_to_latlng_spatialite('8928308280fffff')), 60),
  ('cell_to_latlng_spatialite geometry is the wkb', substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 44, 16) = substr(h3_cell_to_latlng_wkb('8928308280fffff'), 6), 1),
  ('cell_to_latlng_spatialite bounding box minimum', substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 7, 16) = substr(h3_cell_to_latlng_wkb('8928308280fffff'), 6), 1),
  ('cell_to_latlng_spatialite bounding box maximum', substr(h3_cell_to_latlng_spatialite('8928308280fffff'), 23, 16) = substr(h3_cell_to_latlng_wkb('8928308280fffff'), 6), 1),
  ('cell_to_latlng_gpkg header and srs', hex(substr(h3_cell_to_latlng_gpkg('8928308280fffff'), 1, 8)), '47500001E6100000'),
  ('cell_to_latlng_gpkg length', length(h3_cell_to_latlng_gpkg('8928308280fffff')), 29),
  ('cell_to_latlng_gpkg geometry is the wkb', substr(h3_cell_to_latlng_gpkg('8928308280fffff'), 9) = h3_cell_to_latlng_wkb('8928308280fffff'), 1),
  ('cell_to_latlng_wkt integer index', h3_cell_to_latlng_wkt(0x8928308280fffff) = h3_cell_to_latlng_wkt('8928308280fffff'), 1),
  ('cell_to_latlng_geojson integer index', h3_cell_to_latlng_geojson(0x8928308280fffff) = h3_cell_to_latlng_geojson('8928308280fffff'), 1),
  ('cell_to_latlng_wkb integer index', h3_cell_to_latlng_wkb(0x8928308280fffff) = h3_cell_to_latlng_wkb('8928308280fffff'), 1),
  ('cell_to_latlng_spatialite integer index', h3_cell_to_latlng_spatialite(0x8928308280fffff) = h3_cell_to_latlng_spatialite('8928308280fffff'), 1),
  ('cell_to_latlng_gpkg integer index', h3_cell_to_latlng_gpkg(0x8928308280fffff) = h3_cell_to_latlng_gpkg('8928308280fffff'), 1),
  ('cell_to_latlng_wkt null', h3_cell_to_latlng_wkt(null), null),
  ('cell_to_latlng_geojson null', h3_cell_to_latlng_geojson(null), null),
  ('cell_to_latlng_wkb null', h3_cell_to_latlng_wkb(null), null),
  ('cell_to_latlng_spatialite null', h3_cell_to_latlng_spatialite(null), null),
  ('cell_to_latlng_gpkg null', h3_cell_to_latlng_gpkg(null), null);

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
-- platforms, so these check the structure, the high bytes of the first point
-- and that the parts of a BLOB agree with each other. A point is 16 bytes: the
-- points of the WKB polygon start at byte 14, and the SpatiaLite geometry at
-- byte 44 is the WKB from byte 6. A GeoPackage geometry is a header of 40
-- bytes and then the WKB.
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
  ('cell_to_boundary_spatialite type', typeof(h3_cell_to_boundary_spatialite('8928308280fffff')), 'blob'),
  ('cell_to_boundary_spatialite start and srid', hex(substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 1, 6)), '0001E6100000'),
  ('cell_to_boundary_spatialite geometry header', hex(substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 39, 13)), '7C030000000100000007000000'),
  ('cell_to_boundary_spatialite end', hex(substr(h3_cell_to_boundary_spatialite('8928308280fffff'), -1)), 'FE'),
  ('cell_to_boundary_spatialite length', length(h3_cell_to_boundary_spatialite('8928308280fffff')), 164),
  ('cell_to_boundary_spatialite geometry is the wkb', substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 44, 120) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 6), 1),
  ('cell_to_boundary_spatialite min lng', substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 7, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 78, 8), 1),
  ('cell_to_boundary_spatialite min lat', substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 15, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 102, 8), 1),
  ('cell_to_boundary_spatialite max lng', substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 23, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 30, 8), 1),
  ('cell_to_boundary_spatialite max lat', substr(h3_cell_to_boundary_spatialite('8928308280fffff'), 31, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 54, 8), 1),
  ('cell_to_boundary_spatialite distorted pentagon', length(h3_cell_to_boundary_spatialite('81083ffffffffff')), 228),
  ('cell_to_boundary_gpkg type', typeof(h3_cell_to_boundary_gpkg('8928308280fffff')), 'blob'),
  ('cell_to_boundary_gpkg header and srs', hex(substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 1, 8)), '47500003E6100000'),
  ('cell_to_boundary_gpkg length', length(h3_cell_to_boundary_gpkg('8928308280fffff')), 165),
  ('cell_to_boundary_gpkg geometry is the wkb', substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 41) = h3_cell_to_boundary_wkb('8928308280fffff'), 1),
  ('cell_to_boundary_gpkg min lng', substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 9, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 78, 8), 1),
  ('cell_to_boundary_gpkg max lng', substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 17, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 30, 8), 1),
  ('cell_to_boundary_gpkg min lat', substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 25, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 102, 8), 1),
  ('cell_to_boundary_gpkg max lat', substr(h3_cell_to_boundary_gpkg('8928308280fffff'), 33, 8) = substr(h3_cell_to_boundary_wkb('8928308280fffff'), 54, 8), 1),
  ('cell_to_boundary_gpkg integer index', h3_cell_to_boundary_gpkg(0x8928308280fffff) = h3_cell_to_boundary_gpkg('8928308280fffff'), 1),
  ('cell_to_boundary_gpkg distorted pentagon', length(h3_cell_to_boundary_gpkg('81083ffffffffff')), 229),
  ('cell_to_boundary_wkb null', h3_cell_to_boundary_wkb(null), null),
  ('cell_to_boundary_gpkg null', h3_cell_to_boundary_gpkg(null), null),
  ('cell_to_boundary_spatialite null', h3_cell_to_boundary_spatialite(null), null);
