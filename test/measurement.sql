-- Measurement functions.
--
-- See setup.sql for how these tests are written and run.

insert into results values
  ('cell_area km2', round(h3_cell_area('8928308280fffff', 'km2'), 9), 0.109398189),
  ('cell_area m2', round(h3_cell_area('8928308280fffff', 'm2'), 3), 109398.189),
  ('cell_area rads2', printf('%.6e', h3_cell_area('8928308280fffff', 'rads2')), '2.695218e-09'),
  ('cell_area km^2', round(h3_cell_area('8928308280fffff', 'km^2'), 9), 0.109398189),
  ('cell_area m^2', round(h3_cell_area('8928308280fffff', 'm^2'), 3), 109398.189),
  ('cell_area rads^2', printf('%.6e', h3_cell_area('8928308280fffff', 'rads^2')), '2.695218e-09'),
  ('cell_area null', h3_cell_area(null, 'km2'), null),
  ('cell_area null unit', h3_cell_area('8928308280fffff', null), null),
  ('edge_length km', round(h3_edge_length('16928308280fffff', 'km'), 9), 0.209462075),
  ('edge_length m', round(h3_edge_length('16928308280fffff', 'm'), 6), 209.462075),
  ('edge_length rads', printf('%.6e', h3_edge_length('16928308280fffff', 'rads')), '3.287739e-05'),
  ('edge_length null', h3_edge_length(null, 'km'), null),
  ('edge_length null unit', h3_edge_length('16928308280fffff', null), null),
  ('get_hexagon_area_avg km2', round(h3_get_hexagon_area_avg(9, 'km2'), 9), 0.105332513),
  ('get_hexagon_area_avg m2', round(h3_get_hexagon_area_avg(9, 'm2'), 3), 105332.513),
  ('get_hexagon_area_avg km^2', round(h3_get_hexagon_area_avg(9, 'km^2'), 9), 0.105332513),
  ('get_hexagon_area_avg m^2', round(h3_get_hexagon_area_avg(9, 'm^2'), 3), 105332.513),
  ('get_hexagon_area_avg null', h3_get_hexagon_area_avg(null, 'km2'), null),
  ('get_hexagon_area_avg null unit', h3_get_hexagon_area_avg(9, null), null),
  ('get_hexagon_edge_length_avg km', h3_get_hexagon_edge_length_avg(9, 'km'), 0.200786148),
  ('get_hexagon_edge_length_avg m', h3_get_hexagon_edge_length_avg(9, 'm'), 200.7861476),
  ('get_hexagon_edge_length_avg null', h3_get_hexagon_edge_length_avg(null, 'km'), null),
  ('get_hexagon_edge_length_avg null unit', h3_get_hexagon_edge_length_avg(9, null), null),
  ('great_circle_distance km', round(h3_great_circle_distance(0, 0, 0, 90, 'km'), 6), 10007.554678),
  ('great_circle_distance m', round(h3_great_circle_distance(0, 0, 0, 90, 'm'), 3), 10007554.678),
  ('great_circle_distance rads', round(h3_great_circle_distance(0, 0, 0, 90, 'rads'), 9), round(3.141592653589793 / 2, 9)),
  ('great_circle_distance null lat', h3_great_circle_distance(0, 0, null, 90, 'km'), null),
  ('great_circle_distance null unit', h3_great_circle_distance(0, 0, 0, 90, null), null);
