-- The binary points and boundaries, as SpatiaLite reads them.
--
-- See setup.sql for how these tests are written and run. This file is only
-- run if the sqlite3 shell can load mod_spatialite, see CMakeLists.txt.
--
-- SpatiaLite is used as a second opinion on the binary formats: it reads the
-- WKB functions' results with GeomFromWKB, the _spatialite functions' results
-- as its own geometries, and the _gpkg functions' results with GeomFromGPB. It
-- also reads the WKT functions' results. Most tests count the indexes for
-- which the two disagree, which should be none.

.load mod_spatialite

-- Hexagons and pentagons of several resolutions, with cells at the poles and
-- at the antimeridian among the resolution 0 cells
create temp table cells as
  select cell from h3_get_res0_cells_string
  union all select cell from h3_get_pentagons_string(1)
  union all select cell from h3_get_pentagons_string(2)
  union all select cell from h3_cell_to_children('8928308280fffff', 10);

create temp table edges as
  select edge from cells, h3_origin_to_directed_edges(cells.cell);

-- A vertex belongs to more than one of the cells
create temp table vertexes as
  select distinct vertex from cells, h3_cell_to_vertexes(cells.cell);

-- Each index with its WKB, what SpatiaLite makes of the WKB, and the
-- SpatiaLite and GeoPackage geometries that this extension makes
create temp table cell_geometries as
  select cell,
    h3_cell_to_boundary_wkb(cell) as wkb,
    GeomFromWKB(h3_cell_to_boundary_wkb(cell), 4326) as parsed,
    h3_cell_to_boundary_spatialite(cell) as geometry,
    h3_cell_to_boundary_gpkg(cell) as gpkg
  from cells;

create temp table edge_geometries as
  select edge,
    h3_directed_edge_to_boundary_wkb(edge) as wkb,
    GeomFromWKB(h3_directed_edge_to_boundary_wkb(edge), 4326) as parsed,
    h3_directed_edge_to_boundary_spatialite(edge) as geometry,
    h3_directed_edge_to_boundary_gpkg(edge) as gpkg
  from edges;

-- The same for the points: the center of each cell and each vertex
create temp table cell_points as
  select cell,
    h3_cell_to_latlng_wkb(cell) as wkb,
    GeomFromWKB(h3_cell_to_latlng_wkb(cell), 4326) as parsed,
    h3_cell_to_latlng_spatialite(cell) as geometry,
    h3_cell_to_latlng_gpkg(cell) as gpkg
  from cells;

create temp table vertex_points as
  select vertex,
    h3_vertex_to_latlng_wkb(vertex) as wkb,
    GeomFromWKB(h3_vertex_to_latlng_wkb(vertex), 4326) as parsed,
    h3_vertex_to_latlng_spatialite(vertex) as geometry,
    h3_vertex_to_latlng_gpkg(vertex) as gpkg
  from vertexes;

insert into results values
  ('spatialite cells', (select count(*) from cells), 153),
  ('spatialite edges', (select count(*) from edges), 882),
  ('spatialite vertexes', (select count(*) from vertexes), 384);

-- WKB of cells. Coordinates are compared with the GeoJSON ones, which have 15
-- significant digits. A boundary that crosses the antimeridian is not split,
-- so it is not a valid polygon and is left out of the tests that need one.
insert into results values
  ('spatialite cell wkb is read', (select count(*) from cell_geometries where parsed is null), 0),
  ('spatialite cell wkb type', (select count(*) from cell_geometries where GeometryType(parsed) is not 'POLYGON'), 0),
  ('spatialite cell wkb rings', (select count(*) from cell_geometries where NumInteriorRings(parsed) is not 0), 0),
  ('spatialite cell wkb number of points', (select count(*) from cell_geometries where ST_NumPoints(ST_ExteriorRing(parsed)) is not json_array_length(h3_cell_to_boundary_geojson(cell), '$.coordinates[0]')), 0),
  ('spatialite cell wkb points', (
    select count(*) from cell_geometries, json_each(h3_cell_to_boundary_geojson(cell), '$.coordinates[0]') as point
    where printf('%!.15g', ST_X(ST_PointN(ST_ExteriorRing(parsed), point.key + 1))) is not printf('%!.15g', json_extract(point.value, '$[0]'))
      or printf('%!.15g', ST_Y(ST_PointN(ST_ExteriorRing(parsed), point.key + 1))) is not printf('%!.15g', json_extract(point.value, '$[1]'))), 0),
  ('spatialite cell wkb is written the same', (select count(*) from cell_geometries where AsBinary(parsed) is not wkb), 0),
  ('spatialite cell wkb away from the antimeridian', (select count(*) from cell_geometries where MbrMaxX(parsed) - MbrMinX(parsed) < 180), 136),
  ('spatialite cell wkb is valid', (select count(*) from cell_geometries where MbrMaxX(parsed) - MbrMinX(parsed) < 180 and ST_IsValid(parsed) is not 1), 0),
  ('spatialite cell wkb contains its center', (select count(*) from cell_geometries where MbrMaxX(parsed) - MbrMinX(parsed) < 180 and ST_Contains(parsed, MakePoint(h3_cell_to_lng(cell), h3_cell_to_lat(cell), 4326)) is not 1), 0);

-- WKB of directed edges
insert into results values
  ('spatialite edge wkb is read', (select count(*) from edge_geometries where parsed is null), 0),
  ('spatialite edge wkb type', (select count(*) from edge_geometries where GeometryType(parsed) is not 'LINESTRING'), 0),
  ('spatialite edge wkb number of points', (select count(*) from edge_geometries where ST_NumPoints(parsed) is not json_array_length(h3_directed_edge_to_boundary_geojson(edge), '$.coordinates')), 0),
  ('spatialite edge wkb points', (
    select count(*) from edge_geometries, json_each(h3_directed_edge_to_boundary_geojson(edge), '$.coordinates') as point
    where printf('%!.15g', ST_X(ST_PointN(parsed, point.key + 1))) is not printf('%!.15g', json_extract(point.value, '$[0]'))
      or printf('%!.15g', ST_Y(ST_PointN(parsed, point.key + 1))) is not printf('%!.15g', json_extract(point.value, '$[1]'))), 0),
  ('spatialite edge wkb is written the same', (select count(*) from edge_geometries where AsBinary(parsed) is not wkb), 0);

-- WKT. SpatiaLite reads the WKT functions' results too, and writes them and
-- the WKB as the same text. Its text has 6 decimal places, so this shows that
-- the text and the binary functions give the same shape, and the tests above
-- are the ones for the coordinates.
insert into results values
  ('spatialite cell wkt is read', (select count(*) from cell_geometries where GeometryType(GeomFromText(h3_cell_to_boundary_wkt(cell), 4326)) is not 'POLYGON'), 0),
  ('spatialite cell wkt is the wkb', (select count(*) from cell_geometries where AsText(GeomFromText(h3_cell_to_boundary_wkt(cell), 4326)) is not AsText(parsed)), 0),
  ('spatialite cell wkt as text', AsText(GeomFromText(h3_cell_to_boundary_wkt('8928308280fffff'), 4326)), 'POLYGON((-122.4172 37.775198, -122.416128 37.77688, -122.417388 37.778385, -122.419719 37.778207, -122.42079 37.776524, -122.419531 37.77502, -122.4172 37.775198))'),
  ('spatialite edge wkt is read', (select count(*) from edge_geometries where GeometryType(GeomFromText(h3_directed_edge_to_boundary_wkt(edge), 4326)) is not 'LINESTRING'), 0),
  ('spatialite edge wkt is the wkb', (select count(*) from edge_geometries where AsText(GeomFromText(h3_directed_edge_to_boundary_wkt(edge), 4326)) is not AsText(parsed)), 0),
  ('spatialite edge wkt as text', AsText(GeomFromText(h3_directed_edge_to_boundary_wkt('16928308280fffff'), 4326)), 'LINESTRING(-122.4172 37.775198, -122.416128 37.77688)');

-- SpatiaLite geometries. SpatiaLite writes the SRID and the bounding box into
-- the geometry it makes from WKB, so being the same BLOB covers those too.
insert into results values
  ('spatialite cell geometry is what spatialite makes', (select count(*) from cell_geometries where geometry is not parsed), 0),
  ('spatialite cell geometry srid', (select count(*) from cell_geometries where SRID(geometry) is not 4326), 0),
  ('spatialite cell geometry type', (select count(*) from cell_geometries where GeometryType(geometry) is not 'POLYGON'), 0),
  ('spatialite cell geometry as wkb', (select count(*) from cell_geometries where AsBinary(geometry) is not wkb), 0),
  ('spatialite cell geometry bounding box', (select count(*) from cell_geometries where MbrMinX(geometry) is not ST_MinX(parsed) or MbrMinY(geometry) is not ST_MinY(parsed) or MbrMaxX(geometry) is not ST_MaxX(parsed) or MbrMaxY(geometry) is not ST_MaxY(parsed)), 0),
  ('spatialite edge geometry is what spatialite makes', (select count(*) from edge_geometries where geometry is not parsed), 0),
  ('spatialite edge geometry srid', (select count(*) from edge_geometries where SRID(geometry) is not 4326), 0),
  ('spatialite edge geometry type', (select count(*) from edge_geometries where GeometryType(geometry) is not 'LINESTRING'), 0),
  ('spatialite edge geometry as wkb', (select count(*) from edge_geometries where AsBinary(geometry) is not wkb), 0);

-- GeoPackage geometries. SpatiaLite reads them into the same geometries, and
-- writes the same bytes for those geometries as this extension does.
insert into results values
  ('spatialite cell gpkg is a geopackage geometry', (select count(*) from cell_geometries where IsValidGPB(gpkg) is not 1), 0),
  ('spatialite cell gpkg is read', (select count(*) from cell_geometries where GeomFromGPB(gpkg) is not parsed), 0),
  ('spatialite cell gpkg is written the same', (select count(*) from cell_geometries where AsGPB(parsed) is not gpkg), 0),
  ('spatialite edge gpkg is a geopackage geometry', (select count(*) from edge_geometries where IsValidGPB(gpkg) is not 1), 0),
  ('spatialite edge gpkg is read', (select count(*) from edge_geometries where GeomFromGPB(gpkg) is not parsed), 0),
  ('spatialite edge gpkg is written the same', (select count(*) from edge_geometries where AsGPB(parsed) is not gpkg), 0);

-- Points. Their coordinates are the ones that the lat and lng functions give,
-- to the last bit. SpatiaLite writes a GeoPackage point with a bounding box
-- and this extension, as GDAL does, without one, so there is no test that the
-- two write the same bytes.
insert into results values
  ('spatialite center wkb is read', (select count(*) from cell_points where GeometryType(parsed) is not 'POINT'), 0),
  ('spatialite center wkb coordinates', (select count(*) from cell_points where ST_X(parsed) is not h3_cell_to_lng(cell) or ST_Y(parsed) is not h3_cell_to_lat(cell)), 0),
  ('spatialite center wkb is written the same', (select count(*) from cell_points where AsBinary(parsed) is not wkb), 0),
  ('spatialite center wkt is the wkb', (select count(*) from cell_points where AsText(GeomFromText(h3_cell_to_latlng_wkt(cell), 4326)) is not AsText(parsed)), 0),
  ('spatialite center geometry is what spatialite makes', (select count(*) from cell_points where geometry is not MakePoint(h3_cell_to_lng(cell), h3_cell_to_lat(cell), 4326)), 0),
  ('spatialite center geometry from wkb', (select count(*) from cell_points where geometry is not parsed), 0),
  ('spatialite center geometry srid', (select count(*) from cell_points where SRID(geometry) is not 4326), 0),
  ('spatialite center gpkg is a geopackage geometry', (select count(*) from cell_points where IsValidGPB(gpkg) is not 1), 0),
  ('spatialite center gpkg is read', (select count(*) from cell_points where GeomFromGPB(gpkg) is not parsed), 0),
  ('spatialite vertex wkb is read', (select count(*) from vertex_points where GeometryType(parsed) is not 'POINT'), 0),
  ('spatialite vertex wkb coordinates', (select count(*) from vertex_points where ST_X(parsed) is not h3_vertex_to_lng(vertex) or ST_Y(parsed) is not h3_vertex_to_lat(vertex)), 0),
  ('spatialite vertex wkb is written the same', (select count(*) from vertex_points where AsBinary(parsed) is not wkb), 0),
  ('spatialite vertex wkt is the wkb', (select count(*) from vertex_points where AsText(GeomFromText(h3_vertex_to_latlng_wkt(vertex), 4326)) is not AsText(parsed)), 0),
  ('spatialite vertex geometry is what spatialite makes', (select count(*) from vertex_points where geometry is not MakePoint(h3_vertex_to_lng(vertex), h3_vertex_to_lat(vertex), 4326)), 0),
  ('spatialite vertex geometry from wkb', (select count(*) from vertex_points where geometry is not parsed), 0),
  ('spatialite vertex geometry srid', (select count(*) from vertex_points where SRID(geometry) is not 4326), 0),
  ('spatialite vertex gpkg is a geopackage geometry', (select count(*) from vertex_points where IsValidGPB(gpkg) is not 1), 0),
  ('spatialite vertex gpkg is read', (select count(*) from vertex_points where GeomFromGPB(gpkg) is not parsed), 0);

-- Geometry columns, which have triggers that check the type and the SRID of
-- what is inserted. The triggers call SpatiaLite functions, which the shell
-- only allows from a trusted schema.
pragma trusted_schema = 1;
insert into results values
  ('spatialite metadata', InitSpatialMetaData('WGS84'), 1);
create table cell_shapes (cell text primary key);
create table edge_shapes (edge text primary key);
create table cell_centers (cell text primary key);
insert into results values
  ('spatialite polygon column', AddGeometryColumn('cell_shapes', 'shape', 4326, 'POLYGON', 'XY'), 1),
  ('spatialite linestring column', AddGeometryColumn('edge_shapes', 'shape', 4326, 'LINESTRING', 'XY'), 1),
  ('spatialite point column', AddGeometryColumn('cell_centers', 'center', 4326, 'POINT', 'XY'), 1);
insert into cell_shapes select cell, geometry from cell_geometries;
insert into edge_shapes select edge, geometry from edge_geometries;
insert into cell_centers select cell, geometry from cell_points;
insert into results values
  ('spatialite polygon column rows', (select count(*) from cell_shapes where shape is not null), 153),
  ('spatialite linestring column rows', (select count(*) from edge_shapes where shape is not null), 882),
  ('spatialite point column rows', (select count(*) from cell_centers where center is not null), 153);
