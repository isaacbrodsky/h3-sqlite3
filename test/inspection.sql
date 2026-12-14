-- Inspection functions.
--
-- See setup.sql for how these tests are written and run.

insert into results values
  ('get_resolution', h3_get_resolution(0x8928308280fffff), 9),
  ('get_resolution null', h3_get_resolution(null), null),
  ('get_base_cell_number', h3_get_base_cell_number(0x8928308280fffff), 20),
  ('get_base_cell_number null', h3_get_base_cell_number(null), null),
  ('h3_to_string', h3_h3_to_string(0x8928308280fffff), '8928308280fffff'),
  ('h3_to_string null', h3_h3_to_string(null), null),
  ('string_to_h3', h3_string_to_h3('8928308280fffff'), 0x8928308280fffff),
  ('string_to_h3 null', h3_string_to_h3(null), null),
  ('is_valid_cell', h3_is_valid_cell(0x8928308280fffff), 1),
  ('is_valid_cell zero', h3_is_valid_cell(0), 0),
  ('is_valid_cell null', h3_is_valid_cell(null), null),
  ('is_res_class_iii res 9', h3_is_res_class_iii(0x8928308280fffff), 1),
  ('is_res_class_iii res 8', h3_is_res_class_iii(0x8828308281fffff), 0),
  ('is_res_class_iii null', h3_is_res_class_iii(null), null),
  ('is_pentagon hexagon', h3_is_pentagon(0x8928308280fffff), 0),
  ('is_pentagon pentagon', h3_is_pentagon(0x8009fffffffffff), 1),
  ('is_pentagon null', h3_is_pentagon(null), null);

insert into results values
  ('is_valid_index cell', h3_is_valid_index('8928308280fffff'), 1),
  ('is_valid_index directed edge', h3_is_valid_index('16928308280fffff'), 1),
  ('is_valid_index vertex', h3_is_valid_index('229283082803ffff'), 1),
  ('is_valid_index zero', h3_is_valid_index(0), 0),
  ('is_valid_index not an index', h3_is_valid_index('not an index'), 0),
  ('is_valid_index null', h3_is_valid_index(null), null),
  ('get_index_digit', h3_get_index_digit('8928308280fffff', 2), 6),
  ('get_index_digit beyond resolution', h3_get_index_digit('8928308280fffff', 10), 7),
  ('get_index_digit null', h3_get_index_digit(null, 2), null),
  ('get_index_digit null res', h3_get_index_digit('8928308280fffff', null), null),
  ('construct_cell res 0', printf('%x', h3_construct_cell(0, 4)), '8009fffffffffff'),
  ('construct_cell res 3', printf('%x', h3_construct_cell(3, 20, 0, 6, 0)), '832830fffffffff'),
  ('construct_cell from digits', (
      select printf('%x', h3_construct_cell(9, h3_get_base_cell_number(c),
        h3_get_index_digit(c, 1), h3_get_index_digit(c, 2), h3_get_index_digit(c, 3),
        h3_get_index_digit(c, 4), h3_get_index_digit(c, 5), h3_get_index_digit(c, 6),
        h3_get_index_digit(c, 7), h3_get_index_digit(c, 8), h3_get_index_digit(c, 9)))
      from (select '8928308280fffff' as c)), '8928308280fffff'),
  ('construct_cell null res', h3_construct_cell(null, 4), null),
  ('construct_cell null base cell', h3_construct_cell(0, null), null),
  ('construct_cell null digit', h3_construct_cell(1, 4, null), null),
  ('max_face_count hexagon', h3_max_face_count('8928308280fffff'), 2),
  ('max_face_count pentagon', h3_max_face_count('8009fffffffffff'), 5),
  ('max_face_count null', h3_max_face_count(null), null);

-- Functions that give several rows
insert into results values
  ('get_icosahedron_faces', (select group_concat(face) from h3_get_icosahedron_faces('8928308280fffff')), '7'),
  ('get_icosahedron_faces pentagon', (select group_concat(face) from (select face from h3_get_icosahedron_faces('8009fffffffffff') order by 1)), '0,1,2,3,4'),
  ('get_icosahedron_faces within max_face_count', (select count(*) <= h3_max_face_count('8928308280fffff') from h3_get_icosahedron_faces('8928308280fffff')), 1),
  ('get_icosahedron_faces null', (select count(*) from h3_get_icosahedron_faces(null)), 0);
