-- Traversal functions.
--
-- See setup.sql for how these tests are written and run.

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
