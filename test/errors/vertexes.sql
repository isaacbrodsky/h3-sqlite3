-- Vertexes functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_cell_to_vertex('8928308280fffff', 6) -- expect: h3_cell_to_vertex: Argument was outside of acceptable range
select h3_cell_to_vertex('8928308280fffff', 'x') -- expect: h3_cell_to_vertex: expected an integer argument
select h3_vertex_to_lat('20ffffffffffffff') -- expect: h3_vertex_to_lat: Cell argument was not valid
select h3_vertex_to_lng('20ffffffffffffff') -- expect: h3_vertex_to_lng: Cell argument was not valid
select h3_vertex_to_latlng_wkt('20ffffffffffffff') -- expect: h3_vertex_to_latlng_wkt: Cell argument was not valid
select h3_vertex_to_latlng_geojson('20ffffffffffffff') -- expect: h3_vertex_to_latlng_geojson: Cell argument was not valid
select h3_vertex_to_latlng_wkb('20ffffffffffffff') -- expect: h3_vertex_to_latlng_wkb: Cell argument was not valid
select h3_vertex_to_latlng_spatialite('20ffffffffffffff') -- expect: h3_vertex_to_latlng_spatialite: Cell argument was not valid
select h3_vertex_to_latlng_gpkg('20ffffffffffffff') -- expect: h3_vertex_to_latlng_gpkg: Cell argument was not valid

-- Functions that give several rows
select * from h3_cell_to_vertexes('80fffffffffffff') -- expect: h3_cell_to_vertexes: The operation failed but a more specific error is not available
select * from h3_edge_to_vertexes('8928308280fffff') -- expect: h3_edge_to_vertexes: Directed edge argument was not valid
