-- Vertexes functions.
--
-- See setup.sql for how these tests are written and run.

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

-- The location of a vertex as a point, checked as the center of a cell is in
-- indexing.sql. This vertex is the first point of the boundary of the cell.
insert into results values
  ('vertex_to_latlng_wkt', h3_vertex_to_latlng_wkt('229283082803ffff'), 'POINT(-122.417199718417 37.7751977828934)'),
  ('vertex_to_latlng_wkt agrees with lat and lng', h3_vertex_to_latlng_wkt('229283082803ffff') = printf('POINT(%!.15g %!.15g)', h3_vertex_to_lng('229283082803ffff'), h3_vertex_to_lat('229283082803ffff')), 1),
  ('vertex_to_latlng_geojson', h3_vertex_to_latlng_geojson('229283082803ffff'), '{"type":"Point","coordinates":[-122.417199718417,37.7751977828934]}'),
  ('vertex_to_latlng_geojson is json', json_extract(json_object('geometry', h3_vertex_to_latlng_geojson('229283082803ffff')), '$.geometry.type'), 'Point'),
  ('vertex_to_latlng_wkb type', typeof(h3_vertex_to_latlng_wkb('229283082803ffff')), 'blob'),
  ('vertex_to_latlng_wkb header', hex(substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 1, 5)), '0101000000'),
  ('vertex_to_latlng_wkb length', length(h3_vertex_to_latlng_wkb('229283082803ffff')), 21),
  ('vertex_to_latlng_wkb lng', hex(substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 8, 6)), '7266B39A5EC0'),
  ('vertex_to_latlng_wkb lat', hex(substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 16, 6)), '52AE39E34240'),
  ('vertex_to_latlng_spatialite start and srid', hex(substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 1, 6)), '0001E6100000'),
  ('vertex_to_latlng_spatialite geometry header', hex(substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 39, 5)), '7C01000000'),
  ('vertex_to_latlng_spatialite end', hex(substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), -1)), 'FE'),
  ('vertex_to_latlng_spatialite length', length(h3_vertex_to_latlng_spatialite('229283082803ffff')), 60),
  ('vertex_to_latlng_spatialite geometry is the wkb', substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 44, 16) = substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 6), 1),
  ('vertex_to_latlng_spatialite bounding box minimum', substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 7, 16) = substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 6), 1),
  ('vertex_to_latlng_spatialite bounding box maximum', substr(h3_vertex_to_latlng_spatialite('229283082803ffff'), 23, 16) = substr(h3_vertex_to_latlng_wkb('229283082803ffff'), 6), 1),
  ('vertex_to_latlng_gpkg header and srs', hex(substr(h3_vertex_to_latlng_gpkg('229283082803ffff'), 1, 8)), '47500001E6100000'),
  ('vertex_to_latlng_gpkg length', length(h3_vertex_to_latlng_gpkg('229283082803ffff')), 29),
  ('vertex_to_latlng_gpkg geometry is the wkb', substr(h3_vertex_to_latlng_gpkg('229283082803ffff'), 9) = h3_vertex_to_latlng_wkb('229283082803ffff'), 1),
  ('vertex_to_latlng_wkt integer index', h3_vertex_to_latlng_wkt(0x229283082803ffff) = h3_vertex_to_latlng_wkt('229283082803ffff'), 1),
  ('vertex_to_latlng_geojson integer index', h3_vertex_to_latlng_geojson(0x229283082803ffff) = h3_vertex_to_latlng_geojson('229283082803ffff'), 1),
  ('vertex_to_latlng_wkb integer index', h3_vertex_to_latlng_wkb(0x229283082803ffff) = h3_vertex_to_latlng_wkb('229283082803ffff'), 1),
  ('vertex_to_latlng_spatialite integer index', h3_vertex_to_latlng_spatialite(0x229283082803ffff) = h3_vertex_to_latlng_spatialite('229283082803ffff'), 1),
  ('vertex_to_latlng_gpkg integer index', h3_vertex_to_latlng_gpkg(0x229283082803ffff) = h3_vertex_to_latlng_gpkg('229283082803ffff'), 1),
  ('vertex_to_latlng_wkt null', h3_vertex_to_latlng_wkt(null), null),
  ('vertex_to_latlng_geojson null', h3_vertex_to_latlng_geojson(null), null),
  ('vertex_to_latlng_wkb null', h3_vertex_to_latlng_wkb(null), null),
  ('vertex_to_latlng_spatialite null', h3_vertex_to_latlng_spatialite(null), null),
  ('vertex_to_latlng_gpkg null', h3_vertex_to_latlng_gpkg(null), null);

-- Functions that give several rows
insert into results values
  ('cell_to_vertexes', (select group_concat(vertex) from h3_cell_to_vertexes('8928308280fffff')), '229283082803ffff,23928308280bffff,22928308280fffff,23928308280fffff,229283082807ffff,239283082803ffff'),
  ('cell_to_vertexes agrees with cell_to_vertex', (select group_concat(vertex = h3_cell_to_vertex('8928308280fffff', rowid)) from h3_cell_to_vertexes('8928308280fffff')), '1,1,1,1,1,1'),
  ('cell_to_vertexes pentagon', (select count(*) from h3_cell_to_vertexes('8009fffffffffff')), 5),
  ('cell_to_vertexes integer index', (select group_concat(distinct typeof(vertex)) || ' ' || printf('%x', min(vertex)) from h3_cell_to_vertexes(0x8928308280fffff)), 'integer 229283082803ffff'),
  ('cell_to_vertexes null', (select count(*) from h3_cell_to_vertexes(null)), 0),
  ('edge_to_vertexes', (select group_concat(vertex) from h3_edge_to_vertexes('16928308280fffff')), '229283082803ffff,23928308280bffff'),
  ('edge_to_vertexes are the ends of the boundary', (select 'LINESTRING(' || group_concat(printf('%.6f %.6f', h3_vertex_to_lng(vertex), h3_vertex_to_lat(vertex))) || ')' from h3_edge_to_vertexes('14928308280fffff')), 'LINESTRING(-122.419531 37.775020,-122.417200 37.775198)'),
  ('edge_to_vertexes null', (select count(*) from h3_edge_to_vertexes(null)), 0);
