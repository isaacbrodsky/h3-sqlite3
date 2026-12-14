-- Miscellaneous functions.
--
-- See setup.sql for how these tests are written and run.

insert into results values
  ('get_num_cells res 0', h3_get_num_cells(0), 122),
  ('get_num_cells res 15', h3_get_num_cells(15), 569707381193162),
  ('get_num_cells null', h3_get_num_cells(null), null),
  ('res0_cell_count', h3_res0_cell_count(), 122),
  ('pentagon_count', h3_pentagon_count(), 12),
  ('degs_to_rads', round(h3_degs_to_rads(180), 9), round(3.141592653589793, 9)),
  ('degs_to_rads null', h3_degs_to_rads(null), null),
  ('rads_to_degs', h3_rads_to_degs(3.141592653589793), 180.0),
  ('rads_to_degs null', h3_rads_to_degs(null), null);
