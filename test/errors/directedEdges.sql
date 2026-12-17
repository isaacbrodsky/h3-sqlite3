-- Directed edges functions: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

select h3_cells_to_directed_edge('8928308280fffff', '8928308280fffff') -- expect: h3_cells_to_directed_edge: Cell arguments were not neighbors
select h3_cells_to_directed_edge(1.5, '8928308280bffff') -- expect: h3_cells_to_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_cells_to_directed_edge('8928308280fffff', 1.5) -- expect: h3_cells_to_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_get_directed_edge_origin('8928308280fffff') -- expect: h3_get_directed_edge_origin: Directed edge argument was not valid
select h3_get_directed_edge_destination('8928308280fffff') -- expect: h3_get_directed_edge_destination: Directed edge argument was not valid
select h3_reverse_directed_edge('8928308280fffff') -- expect: h3_reverse_directed_edge: Directed edge argument was not valid
select h3_reverse_directed_edge(1.5) -- expect: h3_reverse_directed_edge: H3 index must be an INTEGER or hexadecimal TEXT
select h3_directed_edge_to_boundary_wkt('8928308280fffff') -- expect: h3_directed_edge_to_boundary_wkt: Directed edge argument was not valid
select h3_directed_edge_to_boundary_geojson('8928308280fffff') -- expect: h3_directed_edge_to_boundary_geojson: Directed edge argument was not valid
select h3_directed_edge_to_boundary_wkb('8928308280fffff') -- expect: h3_directed_edge_to_boundary_wkb: Directed edge argument was not valid
select h3_directed_edge_to_boundary_spatialite('8928308280fffff') -- expect: h3_directed_edge_to_boundary_spatialite: Directed edge argument was not valid
select h3_directed_edge_to_boundary_gpkg('8928308280fffff') -- expect: h3_directed_edge_to_boundary_gpkg: Directed edge argument was not valid

-- Functions that give several rows
select * from h3_origin_to_directed_edges(1.5) -- expect: h3_origin_to_directed_edges: H3 index must be an INTEGER or hexadecimal TEXT
select * from h3_directed_edge_to_cells('8928308280fffff') -- expect: h3_directed_edge_to_cells: Directed edge argument was not valid
