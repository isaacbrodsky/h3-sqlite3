-- Directed edges functions.
--
-- See setup.sql for how these tests are written and run.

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

-- Binary boundaries, checked as in indexing.sql. The points of the WKB line
-- start at byte 10, and the SpatiaLite geometry at byte 44 is the WKB from
-- byte 6. A GeoPackage geometry is a header of 40 bytes and then the WKB. The
-- edge runs north east, so its first point is the minimum corner of the
-- bounding box.
insert into results values
  ('directed_edge_to_boundary_wkb header', hex(substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 1, 9)), '010200000002000000'),
  ('directed_edge_to_boundary_wkb length', length(h3_directed_edge_to_boundary_wkb('16928308280fffff')), 41),
  ('directed_edge_to_boundary_wkb first lng', hex(substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 12, 6)), '7266B39A5EC0'),
  ('directed_edge_to_boundary_wkb first lat', hex(substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 20, 6)), '52AE39E34240'),
  ('directed_edge_to_boundary_spatialite start and srid', hex(substr(h3_directed_edge_to_boundary_spatialite('16928308280fffff'), 1, 6)), '0001E6100000'),
  ('directed_edge_to_boundary_spatialite geometry header', hex(substr(h3_directed_edge_to_boundary_spatialite('16928308280fffff'), 39, 9)), '7C0200000002000000'),
  ('directed_edge_to_boundary_spatialite end', hex(substr(h3_directed_edge_to_boundary_spatialite('16928308280fffff'), -1)), 'FE'),
  ('directed_edge_to_boundary_spatialite length', length(h3_directed_edge_to_boundary_spatialite('16928308280fffff')), 80),
  ('directed_edge_to_boundary_spatialite geometry is the wkb', substr(h3_directed_edge_to_boundary_spatialite('16928308280fffff'), 44, 36) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 6), 1),
  ('directed_edge_to_boundary_spatialite bounding box', substr(h3_directed_edge_to_boundary_spatialite('16928308280fffff'), 7, 32) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 10), 1),
  ('directed_edge_to_boundary_gpkg header and srs', hex(substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 1, 8)), '47500003E6100000'),
  ('directed_edge_to_boundary_gpkg length', length(h3_directed_edge_to_boundary_gpkg('16928308280fffff')), 81),
  ('directed_edge_to_boundary_gpkg geometry is the wkb', substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 41) = h3_directed_edge_to_boundary_wkb('16928308280fffff'), 1),
  ('directed_edge_to_boundary_gpkg min lng', substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 9, 8) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 10, 8), 1),
  ('directed_edge_to_boundary_gpkg max lng', substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 17, 8) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 26, 8), 1),
  ('directed_edge_to_boundary_gpkg min lat', substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 25, 8) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 18, 8), 1),
  ('directed_edge_to_boundary_gpkg max lat', substr(h3_directed_edge_to_boundary_gpkg('16928308280fffff'), 33, 8) = substr(h3_directed_edge_to_boundary_wkb('16928308280fffff'), 34, 8), 1),
  ('directed_edge_to_boundary_wkb null', h3_directed_edge_to_boundary_wkb(null), null),
  ('directed_edge_to_boundary_gpkg null', h3_directed_edge_to_boundary_gpkg(null), null),
  ('directed_edge_to_boundary_spatialite null', h3_directed_edge_to_boundary_spatialite(null), null);

-- Functions that give several rows
insert into results values
  ('origin_to_directed_edges', (select group_concat(edge) from h3_origin_to_directed_edges('8928308280fffff')), '11928308280fffff,12928308280fffff,13928308280fffff,14928308280fffff,15928308280fffff,16928308280fffff'),
  ('origin_to_directed_edges are valid', (select sum(h3_is_valid_directed_edge(edge)) from h3_origin_to_directed_edges('8928308280fffff')), 6),
  ('origin_to_directed_edges lead to the neighbors', (select count(*) from h3_origin_to_directed_edges('8928308280fffff') where h3_get_directed_edge_destination(edge) in (select cell from h3_grid_ring('8928308280fffff', 1))), 6),
  ('origin_to_directed_edges pentagon', (select count(*) from h3_origin_to_directed_edges('8009fffffffffff')), 5),
  ('origin_to_directed_edges integer index', (select group_concat(distinct typeof(edge)) || ' ' || printf('%x', min(edge)) from h3_origin_to_directed_edges(0x8928308280fffff)), 'integer 11928308280fffff'),
  ('origin_to_directed_edges null', (select count(*) from h3_origin_to_directed_edges(null)), 0),
  ('directed_edge_to_cells', (select group_concat(cell) from h3_directed_edge_to_cells('16928308280fffff')), '8928308280fffff,8928308280bffff'),
  ('directed_edge_to_cells null', (select count(*) from h3_directed_edge_to_cells(null)), 0);
