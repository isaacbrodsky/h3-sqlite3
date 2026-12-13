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
