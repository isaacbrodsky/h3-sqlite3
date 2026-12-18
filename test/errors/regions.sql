-- Region functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

-- Regions
select * from h3_polygon_wkt_to_cells('POINT(1 2)', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('MULTIPOLYGON(((0 0,1 0,1 1)))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON EMPTY', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON(())', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,0 0))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1),(0.1 0.1,0.2 0.1))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1)', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 --1))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON(((0 0,1 0,1 1)))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON(0 0,1 0,1 1)', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON Z ((0 0 0,1 0 0,1 1 0))', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_geojson_to_cells('{"type":"Point","coordinates":{"x":0}}', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"MultiPolygon","coordinates":{"x":0}}', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"Polygon"}', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"Polygon","coordinates":"none"}', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"Polygon","coordinates":{"x":0}}', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"Polygon","coordinates":', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_wkt_to_cells(5, 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells(x'00', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1))', 16) -- expect: h3_polygon_wkt_to_cells: Resolution argument was outside of acceptable range
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1))', 'x') -- expect: h3_polygon_wkt_to_cells: expected an integer argument
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1))', 15) -- expect: h3_polygon_wkt_to_cells: not enough memory for the rows
select * from h3_polygon_wkt_to_cells('POLYGON((0 0,1 0,1 1))') -- expect: h3_polygon_wkt_to_cells: expected 2 arguments
select * from h3_polygon_wkt_to_cells_experimental('POINT(1 2)', 7) -- expect: h3_polygon_wkt_to_cells_experimental: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells_experimental('POLYGON((0 0,1 0,1 1))', 16) -- expect: h3_polygon_wkt_to_cells_experimental: Resolution argument was outside of acceptable range
select * from h3_polygon_wkt_to_cells_experimental('POLYGON((0 0,1 0,1 1))', 'x') -- expect: h3_polygon_wkt_to_cells_experimental: expected an integer argument
select * from h3_polygon_wkt_to_cells_experimental('POLYGON((0 0,1 0,1 1))', 15) -- expect: h3_polygon_wkt_to_cells_experimental: not enough memory for the rows
select * from h3_polygon_wkt_to_cells_experimental('POLYGON((0 0,1 0,1 1))', 7, 'inside') -- expect: h3_polygon_wkt_to_cells_experimental: containment must be 'center', 'full', 'overlapping' or 'overlapping_bbox'
select * from h3_polygon_wkt_to_cells_experimental('POLYGON((0 0,1 0,1 1))', 7, 1) -- expect: h3_polygon_wkt_to_cells_experimental: containment must be 'center', 'full', 'overlapping' or 'overlapping_bbox'
select * from h3_polygon_wkt_to_cells_string('POINT(1 2)', 7) -- expect: h3_polygon_wkt_to_cells_string: expected a WKT POLYGON
select * from h3_polygon_wkt_to_cells_experimental_string('POLYGON((0 0,1 0,1 1))', 7, 'inside') -- expect: h3_polygon_wkt_to_cells_experimental_string: containment must be 'center', 'full', 'overlapping' or 'overlapping_bbox'
select * from h3_polygon_geojson_to_cells('POLYGON((0 0,1 0,1 1))', 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_wkt_to_cells('{"type":"Polygon","coordinates":{"x":0}}', 7) -- expect: h3_polygon_wkt_to_cells: expected a WKT POLYGON
select * from h3_polygon_geojson_to_cells(5, 7) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells('{"type":"Polygon","coordinates":{"x":0}}', 16) -- expect: h3_polygon_geojson_to_cells: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells_experimental('{"type":"Point"}', 7) -- expect: h3_polygon_geojson_to_cells_experimental: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells_string('not json', 7) -- expect: h3_polygon_geojson_to_cells_string: expected a GeoJSON Polygon
select * from h3_polygon_geojson_to_cells_experimental_string('{"type":"Polygon"}', 7, 'full') -- expect: h3_polygon_geojson_to_cells_experimental_string: expected a GeoJSON Polygon

-- Outlines of sets of cells
select h3_cells_to_multi_polygon_wkt(cell) from (select cell from h3_cell_to_children('8928308280fffff') union all select 0x8a28308280c7fff) -- expect: h3_cells_to_multi_polygon_wkt: Duplicate input
select h3_cells_to_multi_polygon_wkt(cell) from (select cell from h3_cell_to_children('8928308280fffff') union all select 0x8928308280bffff) -- expect: h3_cells_to_multi_polygon_wkt: Cell arguments had incompatible resolutions
select h3_cells_to_multi_polygon_wkt('16928308280fffff') -- expect: h3_cells_to_multi_polygon_wkt: Cell argument was not valid
select h3_cells_to_multi_polygon_wkt(1.5) -- expect: h3_cells_to_multi_polygon_wkt: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cells_to_multi_polygon_geojson('80fffffffffffff') -- expect: h3_cells_to_multi_polygon_geojson: Cell argument was not valid
select h3_cells_to_multi_polygon_geojson('not an index') -- expect: h3_cells_to_multi_polygon_geojson: H3 index text must be 1 to 16 hexadecimal digits
select h3_cells_to_multi_polygon_geojson('8928308280fffff', 1) -- expect: wrong number of arguments to function h3_cells_to_multi_polygon_geojson
