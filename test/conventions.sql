-- Conventions shared by all functions: the forms an H3 index is accepted and
-- returned in, and numbers given as text.
--
-- See setup.sql for how these tests are written and run.

-- H3 indexes as hexadecimal text
insert into results values
  ('text index', h3_get_resolution('8928308280fffff'), 9),
  ('text index upper case', h3_get_resolution('8928308280FFFFF'), 9),
  ('text index 16 digits', h3_string_to_h3('08928308280fffff'), 0x8928308280fffff),
  ('text index from a column', (select h3_cell_to_parent(c, 8) from (select cast('8928308280fffff' as text) as c)), '8828308281fffff'),
  ('string_to_h3 passes integers through', h3_string_to_h3(0x8928308280fffff), 0x8928308280fffff),
  ('h3_to_string lower cases text', h3_h3_to_string('8928308280FFFFF'), '8928308280fffff'),
  ('cell_to_lat text', round(h3_cell_to_lat('8928308280fffff'), 9), 37.776702349),
  ('is_valid_cell text', h3_is_valid_cell('8928308280fffff'), 1),
  ('is_valid_cell not an index', h3_is_valid_cell('not an index'), 0),
  ('is_valid_cell real', h3_is_valid_cell(1.5), 0),
  ('is_valid_cell blob', h3_is_valid_cell(x'08'), 0);

-- Numbers given as text
insert into results values
  ('latlng_to_cell text numbers', printf('%x', h3_latlng_to_cell('37.775938728915946', '-122.41795063018799', '9')), '8928308280fffff');

-- An index is returned in the form it was given
insert into results values
  ('parent of integer', typeof(h3_cell_to_parent(0x8928308280fffff, 8)), 'integer'),
  ('parent of text', typeof(h3_cell_to_parent('8928308280fffff', 8)), 'text'),
  ('parent of integer value', h3_cell_to_parent(0x8928308280fffff, 8), 0x8828308281fffff),
  ('parent of text value', h3_cell_to_parent('8928308280fffff', 8), '8828308281fffff'),
  ('parent of text inferred res', h3_cell_to_parent('8928308280fffff'), '8828308281fffff'),
  ('text result is lower case', h3_cell_to_parent('8928308280FFFFF', 8), '8828308281fffff'),
  ('text result has no leading zero', h3_cell_to_parent('08928308280fffff', 8), '8828308281fffff'),
  ('center child of integer', h3_cell_to_center_child(0x8928308280fffff, 12), 0x8c28308280c01ff),
  ('center child of text', h3_cell_to_center_child('8928308280fffff', 12), '8c28308280c01ff'),
  ('child_pos_to_cell integer parent', h3_child_pos_to_cell(3, 0x872830828ffffff, 9), 0x8928308280fffff),
  ('child_pos_to_cell text parent', h3_child_pos_to_cell(3, '872830828ffffff', 9), '8928308280fffff'),
  ('local_ij_to_cell integer origin', h3_local_ij_to_cell(0x8928308280fffff, 1120, 617), 0x8928308280bffff),
  ('local_ij_to_cell text origin', h3_local_ij_to_cell('8928308280fffff', 1120, 617), '8928308280bffff'),
  ('directed edge of integers', h3_cells_to_directed_edge(0x8928308280fffff, 0x8928308280bffff), 0x16928308280fffff),
  ('directed edge of text', h3_cells_to_directed_edge('8928308280fffff', '8928308280bffff'), '16928308280fffff'),
  ('directed edge follows the first cell, text', h3_cells_to_directed_edge('8928308280fffff', 0x8928308280bffff), '16928308280fffff'),
  ('directed edge follows the first cell, integer', h3_cells_to_directed_edge(0x8928308280fffff, '8928308280bffff'), 0x16928308280fffff),
  ('edge origin of integer', h3_get_directed_edge_origin(0x16928308280fffff), 0x8928308280fffff),
  ('edge origin of text', h3_get_directed_edge_origin('16928308280fffff'), '8928308280fffff'),
  ('edge destination of integer', h3_get_directed_edge_destination(0x16928308280fffff), 0x8928308280bffff),
  ('edge destination of text', h3_get_directed_edge_destination('16928308280fffff'), '8928308280bffff'),
  ('reverse edge of integer', h3_reverse_directed_edge(0x16928308280fffff), 0x11928308280bffff),
  ('reverse edge of text', h3_reverse_directed_edge('16928308280fffff'), '11928308280bffff'),
  ('vertex of integer', h3_cell_to_vertex(0x8928308280fffff, 0), 0x229283082803ffff),
  ('vertex of text', h3_cell_to_vertex('8928308280fffff', 0), '229283082803ffff'),
  ('text results compare equal to a text column', (
      select count(*) from (select '8828308281fffff' as parent, '8928308280fffff' as cell)
      where h3_cell_to_parent(cell, 8) = parent), 1);

-- Functions that create an index return INTEGER, or TEXT with a _string suffix
insert into results values
  ('latlng_to_cell is integer', typeof(h3_latlng_to_cell(37.775938728915946, -122.41795063018799, 9)), 'integer'),
  ('latlng_to_cell_string', h3_latlng_to_cell_string(37.775938728915946, -122.41795063018799, 9), '8928308280fffff'),
  ('latlng_to_cell_string text numbers', h3_latlng_to_cell_string('37.775938728915946', '-122.41795063018799', '9'), '8928308280fffff'),
  ('latlng_to_cell_string null', h3_latlng_to_cell_string(null, 0, 0), null),
  ('construct_cell is integer', typeof(h3_construct_cell(0, 4)), 'integer'),
  ('construct_cell_string res 0', h3_construct_cell_string(0, 4), '8009fffffffffff'),
  ('construct_cell_string res 3', h3_construct_cell_string(3, 20, 0, 6, 0), '832830fffffffff'),
  ('construct_cell_string null', h3_construct_cell_string(null, 4), null),
  ('string_to_h3 of text is integer', typeof(h3_string_to_h3('8928308280fffff')), 'integer'),
  ('h3_to_string of integer is text', typeof(h3_h3_to_string(0x8928308280fffff)), 'text');
