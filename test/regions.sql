-- Region functions.
--
-- See setup.sql for how these tests are written and run.

-- Regions. The polygons are the outline of a cell, whose center children are
-- inside it, and a rectangle with and without a hole.
insert into results values
  ('polygon_wkt_to_cells wkt', (select group_concat(c) from (select printf('%x', cell) as c from h3_polygon_wkt_to_cells(h3_cell_to_boundary_wkt('8928308280fffff'), 10) order by 1)), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('polygon_geojson_to_cells geojson', (select group_concat(c) from (select printf('%x', cell) as c from h3_polygon_geojson_to_cells(h3_cell_to_boundary_geojson('8928308280fffff'), 10) order by 1)), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('polygon_wkt_to_cells rectangle', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7))', 7)), 36),
  ('polygon_wkt_to_cells ring not closed', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8))', 7)), 36),
  ('polygon_wkt_to_cells wkt spaces and case', (select count(*) from h3_polygon_wkt_to_cells('  polygon ( ( -122.5 37.7 , -122.3 37.7,
    -122.3 37.8,-122.5   37.8 ) ) ', 7)), 36),
  ('polygon_wkt_to_cells wkt exponents and signs', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-1.225E2 +37.7,-122.3 3.77e1,-122.3 37.8,-122.5 37.8))', 7)), 36),
  ('polygon_wkt_to_cells wkt hole', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7),(-122.45 37.72,-122.35 37.72,-122.35 37.78,-122.45 37.78,-122.45 37.72))', 7)), 26),
  ('polygon_geojson_to_cells geojson hole', (select count(*) from h3_polygon_geojson_to_cells('{"type":"Polygon","coordinates":[[[-122.5,37.7],[-122.3,37.7],[-122.3,37.8],[-122.5,37.8],[-122.5,37.7]],[[-122.45,37.72],[-122.35,37.72],[-122.35,37.78],[-122.45,37.78],[-122.45,37.72]]]}', 7)), 26),
  ('polygon_geojson_to_cells geojson spaces and other members', (select count(*) from h3_polygon_geojson_to_cells(' { "bbox": null, "coordinates": [ [ [-122.5, 37.7], [-122.3, 37.7], [-122.3, 37.8], [-122.5, 37.8] ] ], "type": "Polygon" }', 7)), 36),
  ('polygon_wkt_to_cells cells are inside', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7))', 7) where h3_cell_to_lng(cell) between -122.5 and -122.3 and h3_cell_to_lat(cell) between 37.7 and 37.8), 36),
  ('polygon_wkt_to_cells more points than the first allocation', (select count(*) from h3_polygon_wkt_to_cells((with recursive n(i) as (select 0 union all select i + 1 from n where i < 100) select 'POLYGON((' || group_concat(printf('%.3f 37.7', -122.5 + i * 0.002)) || ',-122.3 37.8,-122.5 37.8))' from n), 7)), 36),
  ('polygon_wkt_to_cells gives integers', (select group_concat(distinct typeof(cell)) from h3_polygon_wkt_to_cells(h3_cell_to_boundary_wkt('8928308280fffff'), 10)), 'integer'),
  ('polygon_wkt_to_cells_string', (select group_concat(c) from (select cell as c from h3_polygon_wkt_to_cells_string(h3_cell_to_boundary_wkt('8928308280fffff'), 10) order by 1)), '8a28308280c7fff,8a28308280cffff,8a28308280d7fff,8a28308280dffff,8a28308280e7fff,8a28308280effff,8a28308280f7fff'),
  ('polygon_geojson_to_cells_string gives text', (select group_concat(distinct typeof(cell)) from h3_polygon_geojson_to_cells_string(h3_cell_to_boundary_geojson('8928308280fffff'), 10)), 'text'),
  ('polygon_wkt_to_cells_string null', (select count(*) from h3_polygon_wkt_to_cells_string(null, 7)), 0),
  ('polygon_wkt_to_cells_experimental_string', (select typeof(cell) || ' ' || cell from h3_polygon_wkt_to_cells_experimental_string(h3_cell_to_boundary_wkt('8928308280fffff'), 10, 'full')), 'text 8a28308280c7fff'),
  ('polygon_wkt_to_cells_experimental_string default containment', (select count(*) from h3_polygon_wkt_to_cells_experimental_string(h3_cell_to_boundary_wkt('8928308280fffff'), 10)), 7),
  ('polygon_geojson_to_cells_string', (select typeof(cell) || ' ' || count(*) from h3_polygon_geojson_to_cells_string(h3_cell_to_boundary_geojson('8928308280fffff'), 10)), 'text 7'),
  ('polygon_geojson_to_cells_experimental_string', (select typeof(cell) || ' ' || cell from h3_polygon_geojson_to_cells_experimental_string(h3_cell_to_boundary_geojson('8928308280fffff'), 10, 'full')), 'text 8a28308280c7fff'),
  ('polygon_geojson_to_cells null', (select count(*) from h3_polygon_geojson_to_cells(null, 7)), 0),
  ('polygon_wkt_to_cells null', (select count(*) from h3_polygon_wkt_to_cells(null, 7)), 0),
  ('polygon_wkt_to_cells null res', (select count(*) from h3_polygon_wkt_to_cells('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7))', null)), 0),
  ('polygon_wkt_to_cells_experimental', (select count(*) from h3_polygon_wkt_to_cells_experimental('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7),(-122.45 37.72,-122.35 37.72,-122.35 37.78,-122.45 37.78,-122.45 37.72))', 7)), 26),
  ('polygon_wkt_to_cells_experimental center', (select count(*) from h3_polygon_wkt_to_cells_experimental(h3_cell_to_boundary_wkt('8928308280fffff'), 10, 'center')), 7),
  ('polygon_wkt_to_cells_experimental full', (select group_concat(printf('%x', cell)) from h3_polygon_wkt_to_cells_experimental(h3_cell_to_boundary_wkt('8928308280fffff'), 10, 'full')), '8a28308280c7fff'),
  ('polygon_geojson_to_cells_experimental overlapping', (select count(*) from h3_polygon_geojson_to_cells_experimental(h3_cell_to_boundary_geojson('8928308280fffff'), 10, 'overlapping')), 14),
  ('polygon_geojson_to_cells_experimental overlapping_bbox', (select count(*) from h3_polygon_geojson_to_cells_experimental(h3_cell_to_boundary_geojson('8928308280fffff'), 10, 'overlapping_bbox')), 21),
  ('polygon_wkt_to_cells_experimental null', (select count(*) from h3_polygon_wkt_to_cells_experimental(null, 7)), 0),
  ('polygon_wkt_to_cells_experimental null res', (select count(*) from h3_polygon_wkt_to_cells_experimental('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7))', null, 'full')), 0),
  ('polygon_wkt_to_cells_experimental null containment', (select count(*) from h3_polygon_wkt_to_cells_experimental('POLYGON((-122.5 37.7,-122.3 37.7,-122.3 37.8,-122.5 37.8,-122.5 37.7))', 7, null)), 0);
