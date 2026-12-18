/*
 * h3-sqlite3
 * Copyright 2022, 2026 Isaac Brodsky
 */

/** @file functions.h
 * @brief The SQL functions, which h3ext.c registers. Each group is implemented
 * in the source file named for it.
 */

#ifndef H3EXT_FUNCTIONS_H
#define H3EXT_FUNCTIONS_H

#include "sqlite3ext.h"

/* Regions. These are aggregate functions, with a step and a final function. */
void agg_cellsToMultiPolygonStep(sqlite3_context *context, int argc,
                                 sqlite3_value **argv);
void agg_cellsToMultiPolygonWktFinal(sqlite3_context *context);
void agg_cellsToMultiPolygonGeoJsonFinal(sqlite3_context *context);

/* Indexing */
void sql_latLngToCell(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_latLngToCellString(sqlite3_context *context, int argc,
                            sqlite3_value **argv);
void sql_cellToLat(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_cellToLng(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_cellToLatLngWkt(sqlite3_context *context, int argc,
                         sqlite3_value **argv);
void sql_cellToLatLngGeoJson(sqlite3_context *context, int argc,
                             sqlite3_value **argv);
void sql_cellToLatLngWkb(sqlite3_context *context, int argc,
                         sqlite3_value **argv);
void sql_cellToLatLngSpatialite(sqlite3_context *context, int argc,
                                sqlite3_value **argv);
void sql_cellToLatLngGpkg(sqlite3_context *context, int argc,
                          sqlite3_value **argv);
void sql_cellToBoundaryWkt(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_cellToBoundaryGeoJson(sqlite3_context *context, int argc,
                               sqlite3_value **argv);
void sql_cellToBoundaryWkb(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_cellToBoundarySpatialite(sqlite3_context *context, int argc,
                                  sqlite3_value **argv);
void sql_cellToBoundaryGpkg(sqlite3_context *context, int argc,
                            sqlite3_value **argv);

/* Inspection */
void sql_getResolution(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_getBaseCellNumber(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_getIndexDigit(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_constructCell(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_constructCellString(sqlite3_context *context, int argc,
                             sqlite3_value **argv);
void sql_stringToH3(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_h3ToString(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_isValidCell(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_isValidIndex(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_isResClassIII(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_isPentagon(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_maxFaceCount(sqlite3_context *context, int argc, sqlite3_value **argv);

/* Hierarchy */
void sql_cellToParent(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_cellToCenterChild(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_cellToChildrenSize(sqlite3_context *context, int argc,
                            sqlite3_value **argv);
void sql_cellToChildPos(sqlite3_context *context, int argc,
                        sqlite3_value **argv);
void sql_childPosToCell(sqlite3_context *context, int argc,
                        sqlite3_value **argv);

/* Traversal */
void sql_gridDistance(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_areNeighborCells(sqlite3_context *context, int argc,
                          sqlite3_value **argv);
void sql_cellToLocalI(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_cellToLocalJ(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_localIjToCell(sqlite3_context *context, int argc,
                       sqlite3_value **argv);

/* Directed edges */
void sql_cellsToDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv);
void sql_isValidDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv);
void sql_getDirectedEdgeOrigin(sqlite3_context *context, int argc,
                               sqlite3_value **argv);
void sql_getDirectedEdgeDestination(sqlite3_context *context, int argc,
                                    sqlite3_value **argv);
void sql_reverseDirectedEdge(sqlite3_context *context, int argc,
                             sqlite3_value **argv);
void sql_directedEdgeToBoundaryWkt(sqlite3_context *context, int argc,
                                   sqlite3_value **argv);
void sql_directedEdgeToBoundaryGeoJson(sqlite3_context *context, int argc,
                                       sqlite3_value **argv);
void sql_directedEdgeToBoundaryWkb(sqlite3_context *context, int argc,
                                   sqlite3_value **argv);
void sql_directedEdgeToBoundarySpatialite(sqlite3_context *context, int argc,
                                          sqlite3_value **argv);
void sql_directedEdgeToBoundaryGpkg(sqlite3_context *context, int argc,
                                    sqlite3_value **argv);

/* Vertexes */
void sql_cellToVertex(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_vertexToLat(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_vertexToLng(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_vertexToLatLngWkt(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_vertexToLatLngGeoJson(sqlite3_context *context, int argc,
                               sqlite3_value **argv);
void sql_vertexToLatLngWkb(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_vertexToLatLngSpatialite(sqlite3_context *context, int argc,
                                  sqlite3_value **argv);
void sql_vertexToLatLngGpkg(sqlite3_context *context, int argc,
                            sqlite3_value **argv);
void sql_isValidVertex(sqlite3_context *context, int argc,
                       sqlite3_value **argv);

/* Measurement */
void sql_cellArea(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_edgeLength(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_getHexagonAreaAvg(sqlite3_context *context, int argc,
                           sqlite3_value **argv);
void sql_getHexagonEdgeLengthAvg(sqlite3_context *context, int argc,
                                 sqlite3_value **argv);
void sql_greatCircleDistance(sqlite3_context *context, int argc,
                             sqlite3_value **argv);

/* Miscellaneous */
void sql_getNumCells(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_res0CellCount(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_pentagonCount(sqlite3_context *context, int argc,
                       sqlite3_value **argv);
void sql_degsToRads(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_radsToDegs(sqlite3_context *context, int argc, sqlite3_value **argv);
void sql_h3Version(sqlite3_context *context, int argc, sqlite3_value **argv);

#endif
