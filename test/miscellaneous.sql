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
  ('rads_to_degs null', h3_rads_to_degs(null), null),
  ('version', h3_version() glob '[0-9]*.[0-9]*.[0-9]*', 1),
  ('version is text', typeof(h3_version()), 'text');

-- Functions that give several rows
insert into results values
  ('get_res0_cells', (select printf('%d %x %x %d', count(*), min(cell), max(cell), sum(h3_is_pentagon(cell))) from h3_get_res0_cells), '122 8001fffffffffff 80f3fffffffffff 12'),
  ('get_res0_cells with parentheses', (select count(distinct h3_get_base_cell_number(cell)) from h3_get_res0_cells()), 122),
  ('get_pentagons', (select group_concat(printf('%x', cell)) from h3_get_pentagons(1)), '81083ffffffffff,811c3ffffffffff,81303ffffffffff,814c3ffffffffff,81623ffffffffff,81743ffffffffff,817e3ffffffffff,81903ffffffffff,81a63ffffffffff,81c23ffffffffff,81d63ffffffffff,81ea3ffffffffff'),
  ('get_pentagons are pentagons', (select count(*) || ' ' || sum(h3_is_pentagon(cell)) || ' ' || group_concat(distinct h3_get_resolution(cell)) from h3_get_pentagons(15)), '12 12 15'),
  ('get_res0_cells and get_pentagons give integers', (select group_concat(distinct typeof(cell)) from (select cell from h3_get_res0_cells union all select cell from h3_get_pentagons(3))), 'integer'),
  ('get_res0_cells_string', (select count(*) || ' ' || group_concat(distinct typeof(cell)) || ' ' || min(cell) || ' ' || max(cell) from h3_get_res0_cells_string), '122 text 8001fffffffffff 80f3fffffffffff'),
  ('get_res0_cells_string agrees with get_res0_cells', (select count(*) from h3_get_res0_cells_string() as s join h3_get_res0_cells() as i on s.rowid = i.rowid and s.cell = h3_h3_to_string(i.cell)), 122),
  ('get_pentagons_string', (select group_concat(cell) from h3_get_pentagons_string(0)), '8009fffffffffff,801dfffffffffff,8031fffffffffff,804dfffffffffff,8063fffffffffff,8075fffffffffff,807ffffffffffff,8091fffffffffff,80a7fffffffffff,80c3fffffffffff,80d7fffffffffff,80ebfffffffffff'),
  ('get_pentagons_string null', (select count(*) from h3_get_pentagons_string(null)), 0),
  ('get_pentagons null', (select count(*) from h3_get_pentagons(null)), 0);
