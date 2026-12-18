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
