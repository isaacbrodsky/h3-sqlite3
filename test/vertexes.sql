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
