-- Hierarchy functions.
--
-- See setup.sql for how these tests are written and run.

-- cellToParent
insert into results values
  ('cell_to_parent', printf('%x', h3_cell_to_parent(0x8928308280fffff, 3)), '832830fffffffff'),
  ('cell_to_parent inferred res', printf('%x', h3_cell_to_parent(0x8928308280fffff)), '8828308281fffff'),
  ('cell_to_parent null', h3_cell_to_parent(null), null),
  ('cell_to_parent null res', h3_cell_to_parent(0x8928308280fffff, null), null);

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

-- Hierarchy functions that give several rows
insert into results values
  ('cell_to_children', (select group_concat(cell) from h3_cell_to_children('8928308280fffff', 10)), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('cell_to_children inferred res', (select group_concat(cell) from h3_cell_to_children('8928308280fffff')), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('cell_to_children two resolutions finer', (select count(*) || ' ' || count(distinct cell) || ' ' || min(h3_get_resolution(cell)) || ' ' || group_concat(distinct h3_cell_to_parent(cell, 9)) from h3_cell_to_children('8928308280fffff', 11)), '49 49 11 8928308280fffff'),
  ('cell_to_children same res', (select group_concat(cell) from h3_cell_to_children('8928308280fffff', 9)), '8928308280fffff'),
  ('cell_to_children pentagon', (select count(*) from h3_cell_to_children('8009fffffffffff')), 6),
  ('cell_to_children agrees with cell_to_children_size', (select count(*) from h3_cell_to_children('8009fffffffffff', 4)), h3_cell_to_children_size('8009fffffffffff', 4)),
  ('cell_to_children agrees with cell_to_child_pos', (select group_concat(h3_cell_to_child_pos(cell, 9)) from h3_cell_to_children('8928308280fffff')), '0,1,2,3,4,5,6'),
  ('cell_to_children integer index', (select group_concat(printf('%x', cell)) from h3_cell_to_children(0x8928308280fffff, 9)), '8928308280fffff'),
  ('grid_disk_distances integer index', (select typeof(cell) || ' ' || typeof(distance) from h3_grid_disk_distances(0x8928308280fffff, 0)), 'integer integer'),
  ('grid_disk_distances text index', (select typeof(cell) || ' ' || typeof(distance) from h3_grid_disk_distances('8928308280fffff', 0)), 'text integer'),
  ('cell_to_children null', (select count(*) from h3_cell_to_children(null)), 0),
  ('cell_to_children null res', (select count(*) from h3_cell_to_children('8928308280fffff', null)), 0);

-- Sets of cells, which are given as JSON arrays
insert into results values
  ('compact_cells', (select group_concat(cell) from h3_compact_cells((select json_group_array(cell) from h3_cell_to_children('8928308280fffff', 11)))), '8928308280fffff'),
  ('compact_cells nothing to compact', (select group_concat(cell) from h3_compact_cells('["8928308280fffff","8928308280bffff"]')), '8928308280fffff,8928308280bffff'),
  ('compact_cells partly', (select group_concat(c) from (select cell as c from h3_compact_cells((select json_group_array(cell) from (select cell from h3_cell_to_children('8928308280fffff') union all select '8a283082808ffff'))) order by 1)), '8928308280fffff,8a283082808ffff'),
  ('compact_cells text gives text', (select group_concat(distinct typeof(cell)) from h3_compact_cells('["8928308280fffff","8928308280bffff"]')), 'text'),
  ('compact_cells integers give integers', (select group_concat(distinct typeof(cell)) from h3_compact_cells(json_array(0x8928308280fffff, 0x8928308280bffff))), 'integer'),
  ('compact_cells follows the first index', (select group_concat(distinct typeof(cell)) from h3_compact_cells(json_array(0x8928308280fffff, '8928308280bffff'))), 'integer'),
  ('uncompact_cells text gives text', (select group_concat(distinct typeof(cell)) from h3_uncompact_cells('["8928308280fffff"]', 10)), 'text'),
  ('compact_cells integers and text', (select count(*) from h3_compact_cells(json_array(0x8928308280fffff, '8928308280bffff'))), 2),
  ('compact_cells upper case text', (select group_concat(cell) from h3_compact_cells('["8928308280FFFFF"]')), '8928308280fffff'),
  ('compact_cells res 0', (select count(*) from h3_compact_cells((select json_group_array(cell) from h3_get_res0_cells))), 122),
  ('compact_cells more cells than the first allocation', (select count(*) from h3_compact_cells((select json_group_array(cell) from h3_cell_to_children('8009fffffffffff', 3)))), 1),
  ('compact_cells empty', (select count(*) from h3_compact_cells('[]')), 0),
  ('compact_cells null', (select count(*) from h3_compact_cells(null)), 0),
  ('uncompact_cells', (select group_concat(cell) from h3_uncompact_cells('["8928308280fffff"]', 10)), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('uncompact_cells mixed resolutions', (select count(*) || ' ' || group_concat(distinct h3_get_resolution(cell)) from h3_uncompact_cells('["8928308280fffff","8a283082808ffff"]', 11)), '56 11'),
  ('uncompact_cells same res', (select group_concat(printf('%x', cell)) from h3_uncompact_cells(json_array(0x8928308280fffff), 9)), '8928308280fffff'),
  ('uncompact_cells undoes compact_cells', (select count(*) from h3_uncompact_cells((select json_group_array(cell) from h3_compact_cells((select json_group_array(cell) from h3_grid_disk('8928308280fffff', 5)))), 9) where cell in (select cell from h3_grid_disk('8928308280fffff', 5))), 91),
  ('uncompact_cells empty', (select count(*) from h3_uncompact_cells('[]', 9)), 0),
  ('uncompact_cells null', (select count(*) from h3_uncompact_cells(null, 9)), 0),
  ('uncompact_cells null res', (select count(*) from h3_uncompact_cells('["8928308280fffff"]', null)), 0);
