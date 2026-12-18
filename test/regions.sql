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

-- Outlines of sets of cells, from aggregate functions. SQLite does not keep
-- the JSON mark of a result through a subquery, so the test of it calls the
-- aggregate inside json_object.
insert into results values
  ('cells_to_multi_polygon_wkt', (select h3_cells_to_multi_polygon_wkt('8928308280fffff')), 'MULTIPOLYGON(((-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224)))'),
  ('cells_to_multi_polygon_geojson', (select h3_cells_to_multi_polygon_geojson(0x8928308280fffff)), '{"type":"MultiPolygon","coordinates":[[[[-122.419718954148,37.7782068726224],[-122.420790245419,37.7765242069932],[-122.419530628073,37.7750196737926],[-122.417199718417,37.7751977828934],[-122.416128357793,37.7768804484023],[-122.417387976176,37.7783850049309],[-122.419718954148,37.7782068726224]]]]}'),
  ('cells_to_multi_polygon_geojson is json', (select json_extract(json_object('geometry', h3_cells_to_multi_polygon_geojson(cell)), '$.geometry.type') from h3_grid_disk('8928308280fffff', 1)), 'MultiPolygon'),
  ('cells_to_multi_polygon_wkt cells apart', (select h3_cells_to_multi_polygon_wkt(c) from (select '8928308280fffff' as c union all select '89283082847ffff')), 'MULTIPOLYGON(((-122.41272589078 37.7787411391079,-122.413797349254 37.7770585038902,-122.41253776966 37.7755538706661,-122.410206730573 37.7757318493326,-122.409135202758 37.7774144844194,-122.410394783368 37.778919140971,-122.41272589078 37.7787411391079)),((-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224)))'),
  ('cells_to_multi_polygon_geojson merges neighbors', (select printf('%d polygons, %d rings, %d points', json_array_length(g, '$.coordinates'), json_array_length(g, '$.coordinates[0]'), json_array_length(g, '$.coordinates[0][0]')) from (select h3_cells_to_multi_polygon_geojson(cell) as g from h3_grid_disk('8928308280fffff', 1))), '1 polygons, 1 rings, 19 points'),
  -- The cells cover the globe, which has no loops. H3 allocates 0 bytes for
  -- them, which must not be taken for a failed allocation.
  ('cells_to_multi_polygon_geojson globe', (select json_array_length(h3_cells_to_multi_polygon_geojson(cell), '$.coordinates') from h3_get_res0_cells()), 8),
  ('cells_to_multi_polygon_geojson hole', (select printf('%d polygons, %d rings, %d and %d points', json_array_length(g, '$.coordinates'), json_array_length(g, '$.coordinates[0]'), json_array_length(g, '$.coordinates[0][0]'), json_array_length(g, '$.coordinates[0][1]')) from (select h3_cells_to_multi_polygon_geojson(cell) as g from h3_grid_ring('8928308280fffff', 1))), '1 polygons, 2 rings, 19 and 7 points'),
  ('cells_to_multi_polygon_wkt hole', (select substr(w, instr(w, '),(')) from (select h3_cells_to_multi_polygon_wkt(cell) as w from h3_grid_ring('8928308280fffff', 1))), '),(-122.417199718417 37.7751977828934,-122.419530628073 37.7750196737926,-122.420790245419 37.7765242069932,-122.419718954148 37.7782068726224,-122.417387976176 37.7783850049309,-122.416128357793 37.7768804484023,-122.417199718417 37.7751977828934)))'),
  ('cells_to_multi_polygon_geojson undone by polygon_to_cells', (select count(*) from h3_polygon_geojson_to_cells((select json_object('type', 'Polygon', 'coordinates', json_extract(h3_cells_to_multi_polygon_geojson(cell), '$.coordinates[0]')) from h3_grid_ring('8928308280fffff', 2)), 9) where cell in (select cell from h3_grid_ring(0x8928308280fffff, 2))), 12),
  ('cells_to_multi_polygon_wkt more cells than the first allocation', (select n || ' cells, rings apart: ' || instr(w, '),(') from (select count(*) as n, h3_cells_to_multi_polygon_wkt(cell) as w from h3_cell_to_children('8928308280fffff', 12))), '343 cells, rings apart: 0'),
  ('cells_to_multi_polygon_wkt by group', (select group_concat(n || ':' || substr(w, 1, 12)) from (select count(*) as n, h3_cells_to_multi_polygon_wkt(cell) as w from h3_grid_disk_distances('8928308280fffff', 1) group by distance order by distance)), '1:MULTIPOLYGON,6:MULTIPOLYGON'),
  ('cells_to_multi_polygon_wkt leaves out null', (select h3_cells_to_multi_polygon_wkt(c) from (select '8928308280fffff' as c union all select null)), 'MULTIPOLYGON(((-122.419718954148 37.7782068726224,-122.420790245419 37.7765242069932,-122.419530628073 37.7750196737926,-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023,-122.417387976176 37.7783850049309,-122.419718954148 37.7782068726224)))'),
  ('cells_to_multi_polygon_wkt only null', (select h3_cells_to_multi_polygon_wkt(null)), null),
  ('cells_to_multi_polygon_wkt no rows', (select h3_cells_to_multi_polygon_wkt(cell) from h3_grid_disk(null, 1)), null),
  ('cells_to_multi_polygon_geojson no rows', (select h3_cells_to_multi_polygon_geojson(cell) from h3_grid_disk(null, 1)), null);
