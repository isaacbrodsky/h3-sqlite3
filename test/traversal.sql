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

-- Traversal functions that give several rows. The cells of a disk or a ring
-- are in no particular order, so the tests sort them.
insert into results values
  ('grid_disk', (select group_concat(c) from (select cell as c from h3_grid_disk('8928308280fffff', 1) order by 1)), '89283082803ffff,89283082807ffff,8928308280bffff,8928308280fffff,8928308283bffff,89283082873ffff,89283082877ffff'),
  ('grid_disk k 0', (select group_concat(cell) from h3_grid_disk('8928308280fffff', 0)), '8928308280fffff'),
  ('grid_disk k 2', (select count(*) from h3_grid_disk('8928308280fffff', 2)), 19),
  ('grid_disk integer index', (select count(*) from h3_grid_disk(0x8928308280fffff, 2)), 19),
  ('grid_disk pentagon', (select count(*) from h3_grid_disk('8009fffffffffff', 1)), 6),
  ('grid_disk text index gives text', (select group_concat(distinct typeof(cell)) from h3_grid_disk('8928308280fffff', 1)), 'text'),
  ('grid_disk integer index gives integers', (select group_concat(distinct typeof(cell)) from h3_grid_disk(0x8928308280fffff, 1)), 'integer'),
  ('grid_disk upper case text index', (select cell from h3_grid_disk('8928308280FFFFF', 0)), '8928308280fffff'),
  ('grid_disk null origin', (select count(*) from h3_grid_disk(null, 1)), 0),
  ('grid_disk null k', (select count(*) from h3_grid_disk('8928308280fffff', null)), 0),
  ('grid_disk_distances', (select group_concat(c) from (select cell || ':' || distance as c from h3_grid_disk_distances('8928308280fffff', 1) order by 1)), '89283082803ffff:1,89283082807ffff:1,8928308280bffff:1,8928308280fffff:0,8928308283bffff:1,89283082873ffff:1,89283082877ffff:1'),
  ('grid_disk_distances cells at each distance', (select group_concat(distance || 'x' || n) from (select distance, count(*) as n from h3_grid_disk_distances('8928308280fffff', 3) group by 1 order by 1)), '0x1,1x6,2x12,3x18'),
  ('grid_disk_distances agrees with grid_distance', (select count(*) from h3_grid_disk_distances('8928308280fffff', 3) where distance = h3_grid_distance('8928308280fffff', cell)), 37),
  ('grid_disk_distances pentagon', (select group_concat(c) from (select cell || ':' || distance as c from h3_grid_disk_distances('8009fffffffffff', 1) order by 1)), '8001fffffffffff:1,8007fffffffffff:1,8009fffffffffff:0,8011fffffffffff:1,8019fffffffffff:1,801ffffffffffff:1'),
  ('grid_disk_distances null', (select count(*) from h3_grid_disk_distances(null, 1)), 0),
  ('grid_ring', (select group_concat(c) from (select cell as c from h3_grid_ring('8928308280fffff', 1) order by 1)), '89283082803ffff,89283082807ffff,8928308280bffff,8928308283bffff,89283082873ffff,89283082877ffff'),
  ('grid_ring k 0', (select group_concat(cell) from h3_grid_ring('8928308280fffff', 0)), '8928308280fffff'),
  ('grid_ring k 2', (select count(*) from h3_grid_ring('8928308280fffff', 2)), 12),
  ('grid_ring pentagon', (select count(*) from h3_grid_ring('8009fffffffffff', 2)), 10),
  ('grid_ring null', (select count(*) from h3_grid_ring('8928308280fffff', null)), 0),
  ('grid_path_cells', (select group_concat(cell) from h3_grid_path_cells('8928308280fffff', '89283082847ffff')), '8928308280fffff,8928308280bffff,89283082847ffff'),
  ('grid_path_cells to itself', (select group_concat(cell) from h3_grid_path_cells('8928308280fffff', '8928308280fffff')), '8928308280fffff'),
  ('grid_path_cells follows the first index', (select group_concat(distinct typeof(cell)) from h3_grid_path_cells(0x8928308280fffff, '89283082847ffff')), 'integer'),
  ('grid_path_cells null origin', (select count(*) from h3_grid_path_cells(null, '89283082847ffff')), 0),
  ('grid_path_cells null destination', (select count(*) from h3_grid_path_cells('8928308280fffff', null)), 0);
