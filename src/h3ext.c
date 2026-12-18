/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file h3ext.c
 * @brief Entry point of the extension, which registers the SQL functions.
 */

#include "h3ext.h"
#include "common.h"
#include "functions.h"
#include "tables.h"

SQLITE_EXTENSION_INIT1

/** An SQL function provided by this extension. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  void (*function)(sqlite3_context *, int, sqlite3_value **);
  int argc;  /**< Number of arguments, or -1 for any number */
  int flags; /**< Function flags in addition to the ones all functions have */
} H3ExtFunction;

/*
 * Flag for functions that mark their result as JSON. Versions of SQLite that
 * do not have the flag do not need it.
 */
#ifdef SQLITE_RESULT_SUBTYPE
#define H3EXT_RESULT_SUBTYPE SQLITE_RESULT_SUBTYPE
#else
#define H3EXT_RESULT_SUBTYPE 0
#endif

/** An aggregate SQL function provided by this extension, of one argument. */
typedef struct {
  const char *name; /**< SQL name, also used to prefix error messages */
  void (*step)(sqlite3_context *, int, sqlite3_value **);
  void (*final)(sqlite3_context *);
  int flags; /**< Function flags in addition to the ones all functions have */
} H3ExtAggregate;

/** Every aggregate SQL function in the extension. */
static const H3ExtAggregate h3extAggregates[] = {
    // Regions
    {"h3_cells_to_multi_polygon_wkt", agg_cellsToMultiPolygonStep,
     agg_cellsToMultiPolygonWktFinal, 0},
    {"h3_cells_to_multi_polygon_geojson", agg_cellsToMultiPolygonStep,
     agg_cellsToMultiPolygonGeoJsonFinal, H3EXT_RESULT_SUBTYPE},
};

/**
 * Every SQL function in the extension. A name appears more than once when the
 * function accepts different numbers of arguments.
 */
static const H3ExtFunction h3extFunctions[] = {
    // Indexing
    {"h3_latlng_to_cell", sql_latLngToCell, 3, 0},
    {"h3_latlng_to_cell_string", sql_latLngToCellString, 3, 0},
    {"h3_cell_to_lat", sql_cellToLat, 1, 0},
    {"h3_cell_to_lng", sql_cellToLng, 1, 0},
    {"h3_cell_to_latlng_wkt", sql_cellToLatLngWkt, 1, 0},
    {"h3_cell_to_latlng_geojson", sql_cellToLatLngGeoJson, 1,
     H3EXT_RESULT_SUBTYPE},
    {"h3_cell_to_latlng_wkb", sql_cellToLatLngWkb, 1, 0},
    {"h3_cell_to_latlng_spatialite", sql_cellToLatLngSpatialite, 1, 0},
    {"h3_cell_to_latlng_gpkg", sql_cellToLatLngGpkg, 1, 0},
    {"h3_cell_to_boundary_wkt", sql_cellToBoundaryWkt, 1, 0},
    {"h3_cell_to_boundary_geojson", sql_cellToBoundaryGeoJson, 1,
     H3EXT_RESULT_SUBTYPE},
    {"h3_cell_to_boundary_wkb", sql_cellToBoundaryWkb, 1, 0},
    {"h3_cell_to_boundary_spatialite", sql_cellToBoundarySpatialite, 1, 0},
    {"h3_cell_to_boundary_gpkg", sql_cellToBoundaryGpkg, 1, 0},
    // Inspection
    {"h3_get_resolution", sql_getResolution, 1, 0},
    {"h3_get_base_cell_number", sql_getBaseCellNumber, 1, 0},
    {"h3_get_index_digit", sql_getIndexDigit, 2, 0},
    {"h3_construct_cell", sql_constructCell, -1, 0},
    {"h3_construct_cell_string", sql_constructCellString, -1, 0},
    {"h3_string_to_h3", sql_stringToH3, 1, 0},
    {"h3_h3_to_string", sql_h3ToString, 1, 0},
    {"h3_is_valid_cell", sql_isValidCell, 1, 0},
    {"h3_is_valid_index", sql_isValidIndex, 1, 0},
    {"h3_is_res_class_iii", sql_isResClassIII, 1, 0},
    {"h3_is_pentagon", sql_isPentagon, 1, 0},
    {"h3_max_face_count", sql_maxFaceCount, 1, 0},
    // Hierarchy
    {"h3_cell_to_parent", sql_cellToParent, 1, 0},
    {"h3_cell_to_parent", sql_cellToParent, 2, 0},
    {"h3_cell_to_center_child", sql_cellToCenterChild, 1, 0},
    {"h3_cell_to_center_child", sql_cellToCenterChild, 2, 0},
    {"h3_cell_to_children_size", sql_cellToChildrenSize, 1, 0},
    {"h3_cell_to_children_size", sql_cellToChildrenSize, 2, 0},
    {"h3_cell_to_child_pos", sql_cellToChildPos, 2, 0},
    {"h3_child_pos_to_cell", sql_childPosToCell, 3, 0},
    // Traversal
    {"h3_grid_distance", sql_gridDistance, 2, 0},
    {"h3_are_neighbor_cells", sql_areNeighborCells, 2, 0},
    {"h3_cell_to_local_i", sql_cellToLocalI, 2, 0},
    {"h3_cell_to_local_j", sql_cellToLocalJ, 2, 0},
    {"h3_local_ij_to_cell", sql_localIjToCell, 3, 0},
    // Directed edges
    {"h3_cells_to_directed_edge", sql_cellsToDirectedEdge, 2, 0},
    {"h3_is_valid_directed_edge", sql_isValidDirectedEdge, 1, 0},
    {"h3_get_directed_edge_origin", sql_getDirectedEdgeOrigin, 1, 0},
    {"h3_get_directed_edge_destination", sql_getDirectedEdgeDestination, 1, 0},
    {"h3_reverse_directed_edge", sql_reverseDirectedEdge, 1, 0},
    {"h3_directed_edge_to_boundary_wkt", sql_directedEdgeToBoundaryWkt, 1, 0},
    {"h3_directed_edge_to_boundary_geojson", sql_directedEdgeToBoundaryGeoJson,
     1, H3EXT_RESULT_SUBTYPE},
    {"h3_directed_edge_to_boundary_wkb", sql_directedEdgeToBoundaryWkb, 1, 0},
    {"h3_directed_edge_to_boundary_spatialite",
     sql_directedEdgeToBoundarySpatialite, 1, 0},
    {"h3_directed_edge_to_boundary_gpkg", sql_directedEdgeToBoundaryGpkg, 1, 0},
    // Vertexes
    {"h3_cell_to_vertex", sql_cellToVertex, 2, 0},
    {"h3_vertex_to_lat", sql_vertexToLat, 1, 0},
    {"h3_vertex_to_lng", sql_vertexToLng, 1, 0},
    {"h3_vertex_to_latlng_wkt", sql_vertexToLatLngWkt, 1, 0},
    {"h3_vertex_to_latlng_geojson", sql_vertexToLatLngGeoJson, 1,
     H3EXT_RESULT_SUBTYPE},
    {"h3_vertex_to_latlng_wkb", sql_vertexToLatLngWkb, 1, 0},
    {"h3_vertex_to_latlng_spatialite", sql_vertexToLatLngSpatialite, 1, 0},
    {"h3_vertex_to_latlng_gpkg", sql_vertexToLatLngGpkg, 1, 0},
    {"h3_is_valid_vertex", sql_isValidVertex, 1, 0},
    // Measurement
    {"h3_cell_area", sql_cellArea, 2, 0},
    {"h3_edge_length", sql_edgeLength, 2, 0},
    {"h3_get_hexagon_area_avg", sql_getHexagonAreaAvg, 2, 0},
    {"h3_get_hexagon_edge_length_avg", sql_getHexagonEdgeLengthAvg, 2, 0},
    {"h3_great_circle_distance", sql_greatCircleDistance, 5, 0},
    // Miscellaneous
    {"h3_get_num_cells", sql_getNumCells, 1, 0},
    {"h3_res0_cell_count", sql_res0CellCount, 0, 0},
    {"h3_pentagon_count", sql_pentagonCount, 0, 0},
    {"h3_degs_to_rads", sql_degsToRads, 1, 0},
    {"h3_rads_to_degs", sql_radsToDegs, 1, 0},
    {"h3_version", sql_h3Version, 0, 0},
};

int sqlite3_hext_init(sqlite3 *db, char **pzErrMsg,
                      const sqlite3_api_routines *pApi) {
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg; /* Unused parameter */
  int count = sizeof(h3extFunctions) / sizeof(h3extFunctions[0]);
  for (int i = 0; i < count; i++) {
    const H3ExtFunction *f = &h3extFunctions[i];
    int rc = sqlite3_create_function(db, f->name, f->argc,
                                     SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                         SQLITE_DETERMINISTIC | f->flags,
                                     (void *)f->name, f->function, 0, 0);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  count = sizeof(h3extAggregates) / sizeof(h3extAggregates[0]);
  for (int i = 0; i < count; i++) {
    const H3ExtAggregate *f = &h3extAggregates[i];
    int rc = sqlite3_create_function(db, f->name, 1,
                                     SQLITE_UTF8 | SQLITE_INNOCUOUS |
                                         SQLITE_DETERMINISTIC | f->flags,
                                     (void *)f->name, 0, f->step, f->final);
    if (rc != SQLITE_OK) {
      return rc;
    }
  }
  // Chain to register table functions
  return registerTableFunctions(db);
}
