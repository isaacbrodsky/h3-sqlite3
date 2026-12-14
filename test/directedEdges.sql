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
