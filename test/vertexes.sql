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
