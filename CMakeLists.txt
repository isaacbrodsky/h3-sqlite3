# Copyright 2022, 2026 Isaac Brodsky
#
# Parts adapted from H3 CMakeLists.txt,
# Copyright 2022 Uber Technologies, Inc.
# Used under the Apache 2.0 license.

cmake_minimum_required(VERSION 3.20)

project(h3-sqlite3 LANGUAGES C)

set(H3EXT_VERSION 4.6.0)

# The H3 release that is built into the extension. The commit is the one the
# tag points at, so that the build does not change if the tag is moved.
set(H3_VERSION 4.6.0)
set(H3_GIT_COMMIT 33ec62807261311a26eb59f8a1c95163c988efff)
set(H3_GIT_REPOSITORY "https://github.com/uber/h3" CACHE STRING
    "Git repository to download H3 from")
set(H3_SOURCE_DIR "" CACHE PATH
    "Build H3 from this source directory instead of downloading it")

option(ENABLE_COVERAGE "Enable compiling with coverage (Debug builds)." OFF)
option(ENABLE_UBSAN "Build the extension and H3 with UBSan." OFF)
option(ENABLE_ASAN "Build the extension and H3 with ASan (gcc on Linux)." OFF)
option(ENABLE_VALGRIND "Run the tests under Valgrind." OFF)
option(REQUIRE_SPATIALITE
       "Fail to configure if the SpatiaLite tests cannot be run." OFF)
option(BUILD_FUZZERS "Build a fuzzer for each SQL function, and test them." ON)
option(ENABLE_LIBFUZZER
    "Build the fuzzers with libFuzzer, ASan and UBSan (clang)." OFF)

# Sanitizer flags, used for both the extension and H3. A sanitizer error stops
# the process, so that the test that caused it fails.
set(SANITIZER_FLAGS "")
if(ENABLE_UBSAN)
    list(APPEND SANITIZER_FLAGS -fsanitize=undefined -fno-sanitize-recover=all)
endif()
if(ENABLE_ASAN)
    list(APPEND SANITIZER_FLAGS -fsanitize=address)
endif()
if(SANITIZER_FLAGS)
    list(APPEND SANITIZER_FLAGS -fno-omit-frame-pointer -g)
endif()
list(JOIN SANITIZER_FLAGS " " SANITIZER_FLAGS_STRING)

set(LIB_SOURCE_FILES
    src/h3ext.c
    src/h3ext.h
    src/allocator.c
    src/allocator.h
    src/common.c
    src/common.h
    src/functions.h
    src/tables.c
    src/tables.h
    src/regions.c
    src/indexing.c
    src/inspection.c
    src/hierarchy.c
    src/traversal.c
    src/directedEdges.c
    src/vertexes.c
    src/measurement.c
    src/miscellaneous.c)
set(OTHER_SOURCE_FILES
    test/oom.c
    test/boundaries.c
    test/h3_allocator.c
    fuzzers/fuzzer.c
    fuzzers/arguments.c
    fuzzers/arguments.h
    fuzzers/guards.c
    fuzzers/guards.h)

include(CMakeDependentOption)

set(ALL_SOURCE_FILES
    ${LIB_SOURCE_FILES} ${OTHER_SOURCE_FILES})

# H3 is built as a static library in its own build tree and linked into the
# extension, so that the extension is one self-contained loadable library.
# Building it as an external project keeps H3's CMake options and targets (it
# also has ENABLE_FORMAT, docs and so on) apart from the ones in this file.
include(ExternalProject)
set(H3_PREFIX_DIR "${CMAKE_CURRENT_BINARY_DIR}/h3")
set(H3_INSTALL_DIR "${H3_PREFIX_DIR}/install")
set(H3_STATIC_LIB
    "${H3_INSTALL_DIR}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}h3${CMAKE_STATIC_LIBRARY_SUFFIX}")
if(H3_SOURCE_DIR)
    set(H3_SOURCE_ARGS SOURCE_DIR "${H3_SOURCE_DIR}")
else()
    set(H3_SOURCE_ARGS
        GIT_REPOSITORY "${H3_GIT_REPOSITORY}"
        GIT_TAG ${H3_GIT_COMMIT})
endif()
ExternalProject_Add(h3_external
    PREFIX "${H3_PREFIX_DIR}"
    ${H3_SOURCE_ARGS}
    UPDATE_DISCONNECTED ON
    CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${H3_INSTALL_DIR}
        -DCMAKE_INSTALL_LIBDIR=lib
        -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON
        "-DCMAKE_C_FLAGS=${CMAKE_C_FLAGS} ${SANITIZER_FLAGS_STRING}"
        -DBUILD_SHARED_LIBS=OFF
        -DBUILD_BENCHMARKS=OFF
        -DBUILD_FILTERS=OFF
        -DBUILD_FUZZERS=OFF
        -DBUILD_GENERATORS=OFF
        -DBUILD_TESTING=OFF
        -DENABLE_DOCS=OFF
        -DENABLE_FORMAT=OFF
        -DENABLE_LINTING=OFF
        # H3 allocates through the h3ext_ functions in src/allocator.c, which
        # allocate from SQLite
        -DH3_ALLOC_PREFIX=h3ext_
    BUILD_BYPRODUCTS "${H3_STATIC_LIB}")

# The include directory has to exist when the imported target is defined.
file(MAKE_DIRECTORY "${H3_INSTALL_DIR}/include")
add_library(h3_vendored STATIC IMPORTED)
set_target_properties(h3_vendored PROPERTIES
    IMPORTED_LOCATION "${H3_STATIC_LIB}"
    INTERFACE_INCLUDE_DIRECTORIES "${H3_INSTALL_DIR}/include")
add_dependencies(h3_vendored h3_external)

find_package(SQLite3 REQUIRED)

# Always a shared library, as SQLite loads it at run time.
add_library(h3ext SHARED ${LIB_SOURCE_FILES})
# Only the SQLite headers are needed: a loadable extension calls SQLite through
# the function table it is handed, so it does not link against libsqlite3.
target_include_directories(h3ext PRIVATE ${SQLite3_INCLUDE_DIRS})
target_link_libraries(h3ext PRIVATE h3_vendored)
# The source files share functions with each other that are not for export.
# The entry point is marked for export in the source.
set_target_properties(h3ext PROPERTIES C_VISIBILITY_PRESET hidden)
if(UNIX)
    target_link_libraries(h3ext PRIVATE m)
endif()
if(WIN32)
    # Name the library libh3ext on Windows as well, so that it is loaded by
    # the same name on every platform.
    set_target_properties(h3ext PROPERTIES PREFIX "lib")
endif()
if(SANITIZER_FLAGS)
    target_compile_options(h3ext PRIVATE ${SANITIZER_FLAGS})
    target_link_options(h3ext PRIVATE ${SANITIZER_FLAGS})
endif()

# Do not export the H3 library's own symbols from the extension, so that they
# cannot clash with another copy of H3 in the process that loads it.
# A Windows DLL exports only what is marked for export, so this is not needed
# there.
if(NOT MSVC)
    include(CheckLinkerFlag)
    check_linker_flag(C "-Wl,--exclude-libs,ALL" HAVE_EXCLUDE_LIBS)
    if(HAVE_EXCLUDE_LIBS)
        target_link_options(h3ext PRIVATE "-Wl,--exclude-libs,ALL")
    endif()
endif()
if(NOT WIN32)
    # Compiler options are set only on non-Windows, since these options
    # are not correct for MSVC.
    target_compile_options(h3ext PRIVATE -Wall)

    target_compile_options(h3ext PRIVATE $<$<CONFIG:Debug>:-gdwarf-2 -g3 -O0 -fno-inline -fno-eliminate-unused-debug-types>)

    if(ENABLE_COVERAGE)
        target_compile_options(h3ext PRIVATE $<$<CONFIG:Debug>:--coverage>)
        # --coverage is not passed to the linker, so this option is needed
        # to fully enable coverage.
        target_link_options(h3ext PRIVATE $<$<CONFIG:Debug>:--coverage>)
    endif()

    option(WARNINGS_AS_ERRORS "Warnings are treated as errors" OFF)
    if(WARNINGS_AS_ERRORS)
        target_compile_options(h3ext PRIVATE -Werror)
    endif()
endif()

# Automatic code formatting
# The clang-format version to use is pinned in dev-requirements.txt. Give
# preference to an executable named for that major version, such as
# clang-format-23, for those with several versions installed.
set(CLANG_FORMAT_NAMES clang-format)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/dev-requirements.txt"
     CLANG_FORMAT_REQUIREMENT REGEX "^clang-format==[0-9]+")
if(CLANG_FORMAT_REQUIREMENT MATCHES "^clang-format==([0-9]+)")
    list(INSERT CLANG_FORMAT_NAMES 0 clang-format-${CMAKE_MATCH_1})
endif()
find_program(CLANG_FORMAT_PATH NAMES ${CLANG_FORMAT_NAMES})
cmake_dependent_option(
    ENABLE_FORMAT "Enable running clang-format before compiling" ON
    "CLANG_FORMAT_PATH" OFF)
if(ENABLE_FORMAT)
    # Format
    add_custom_target(format
        COMMAND ${CLANG_FORMAT_PATH}
        -style=file
        -i
        ${ALL_SOURCE_FILES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Formatting sources"
        )
    # Always do formatting
    add_dependencies(h3ext format)
elseif(NOT CLANG_FORMAT_PATH)
    message(WARNING "clang-format was not detected, "
                    "so automatic source code reformatting is disabled")
endif()

option(ENABLE_LINTING "Run clang-tidy on source files" ON)
find_program(CLANG_TIDY_PATH "clang-tidy")
cmake_dependent_option(
    ENABLE_LINTING "Enable running clang-tidy on sources during compilation" ON
    "CLANG_TIDY_PATH" OFF)
if(ENABLE_LINTING)
    set_target_properties(h3ext PROPERTIES C_CLANG_TIDY "${CLANG_TIDY_PATH}")
elseif(NOT CLANG_TIDY_PATH)
    message(WARNING "clang-tidy was not detected, "
                  "so source code linting is disabled")
endif()

# Docs
find_package(Doxygen)
option(ENABLE_DOCS "Enable building documentation." ON)
if(DOXYGEN_FOUND AND ENABLE_DOCS)
    set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_MAKE_CLEAN_FILES "${CMAKE_CURRENT_BINARY_DIR}/dev-docs/_build")
    configure_file(dev-docs/Doxyfile.in
        dev-docs/Doxyfile
        ESCAPE_QUOTES
        )
    add_custom_target(docs
        ALL
        ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/dev-docs/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/dev-docs
        COMMENT "Generating API documentation with Doxygen" VERBATIM
        )
else()
    add_custom_target(docs
        echo "Doxygen was not installed when CMake was run or ENABLE_DOCS was OFF. Check that Doxygen is installed and rerun `cmake .`" VERBATIM
        )
endif()

# Testing. The tests are SQL scripts run by the sqlite3 command line shell,
# from the directory holding the extension so that they can `.load ./libh3ext`.
enable_testing()
find_program(SQLITE3_EXECUTABLE sqlite3)

# Command that the tests run sqlite3 under. The sqlite3 shell is not built with
# a sanitizer itself, so the ASan runtime has to be loaded before it starts.
set(TEST_WRAPPER "")
if(ENABLE_ASAN)
    execute_process(
        COMMAND ${CMAKE_C_COMPILER} -print-file-name=libasan.so
        OUTPUT_VARIABLE ASAN_RUNTIME
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT IS_ABSOLUTE "${ASAN_RUNTIME}")
        message(FATAL_ERROR "ENABLE_ASAN could not find libasan.so. "
                            "It needs gcc on Linux.")
    endif()
    # Leak checking is left to Valgrind: at exit the sqlite3 shell still holds
    # memory of its own, which ASan would report.
    list(APPEND TEST_WRAPPER ${CMAKE_COMMAND} -E env
        "LD_PRELOAD=${ASAN_RUNTIME}"
        "ASAN_OPTIONS=detect_leaks=0:exitcode=99")
endif()
if(ENABLE_VALGRIND)
    find_program(VALGRIND_EXECUTABLE valgrind REQUIRED)
    # Valgrind reports memory that SQLite still holds, such as its page cache, as possibly lost.
    list(APPEND TEST_WRAPPER ${VALGRIND_EXECUTABLE} --track-origins=yes
        --leak-check=full --errors-for-leak-kinds=definite
        --error-exitcode=99)
endif()

if(SQLITE3_EXECUTABLE)
    set(TEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/test)
    set(TEST_NAMES "")
    # Results that should match expected values. One test for each source
    # file, and one for the conventions that all functions share.
    foreach(group conventions indexing inspection hierarchy traversal
            directedEdges vertexes measurement miscellaneous tables
            regions)
        add_test(NAME test_${group}
            COMMAND ${TEST_WRAPPER} ${SQLITE3_EXECUTABLE} -bail :memory:
                    ".read ${TEST_DIR}/setup.sql"
                    ".read ${TEST_DIR}/${group}.sql"
                    ".read ${TEST_DIR}/check.sql"
            WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
        list(APPEND TEST_NAMES test_${group})
    endforeach()
    # Statements that should fail with a given message
    foreach(group arguments conventions inspection hierarchy traversal
            directedEdges vertexes measurement miscellaneous tables
            regions loading)
        add_test(NAME test_errors_${group}
            COMMAND ${CMAKE_COMMAND}
                    -DSQLITE3_EXECUTABLE=${SQLITE3_EXECUTABLE}
                    "-DTEST_WRAPPER=${TEST_WRAPPER}"
                    -DERRORS_FILE=${TEST_DIR}/errors/${group}.sql
                    -P ${TEST_DIR}/run_error_tests.cmake
            WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
        list(APPEND TEST_NAMES test_errors_${group})
    endforeach()
    # Examples in the function reference, which should print what it says
    add_test(NAME test_doc_examples
        COMMAND ${CMAKE_COMMAND}
                -DSQLITE3_EXECUTABLE=${SQLITE3_EXECUTABLE}
                "-DTEST_WRAPPER=${TEST_WRAPPER}"
                -DDOCS_DIR=${CMAKE_CURRENT_SOURCE_DIR}/docs/api
                -P ${TEST_DIR}/run_doc_examples.cmake
        WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
    list(APPEND TEST_NAMES test_doc_examples)
    # Failing memory allocations. The program is the host of the extension
    # instead of the sqlite3 shell, as only the host can replace the allocator
    # that SQLite uses.
    add_executable(oom test/oom.c)
    target_link_libraries(oom PRIVATE SQLite::SQLite3)
    add_test(NAME test_oom
        COMMAND ${TEST_WRAPPER} $<TARGET_FILE:oom> ./libh3ext
        WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
    list(APPEND TEST_NAMES test_oom)
    # Binary boundaries, compared with the ones that H3 gives. The program
    # links H3 itself, as SQL cannot read a coordinate out of a BLOB.
    # H3 allocates through functions that the extension defines, so a program
    # that links H3 by itself needs h3_allocator.c
    add_executable(boundaries test/boundaries.c test/h3_allocator.c)
    target_link_libraries(boundaries PRIVATE SQLite::SQLite3 h3_vendored)
    if(UNIX)
        target_link_libraries(boundaries PRIVATE m)
    endif()
    if(SANITIZER_FLAGS)
        # H3 is built with the sanitizer, so what links it has to be as well
        target_compile_options(boundaries PRIVATE ${SANITIZER_FLAGS})
        target_link_options(boundaries PRIVATE ${SANITIZER_FLAGS})
    endif()
    add_test(NAME test_boundaries
        COMMAND ${TEST_WRAPPER} $<TARGET_FILE:boundaries> ./libh3ext
        WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
    list(APPEND TEST_NAMES test_boundaries)
    # Binary boundaries as SpatiaLite reads them, if the sqlite3 shell can
    # load it. SpatiaLite and the libraries it uses are not built for ASan
    # and Valgrind, so the test is not run under them.
    set(SPATIALITE_PROBE "not tried")
    if(ENABLE_ASAN OR ENABLE_VALGRIND)
        set(SPATIALITE_MISSING "the tests are run under ASan or Valgrind")
    else()
        execute_process(
            COMMAND ${SQLITE3_EXECUTABLE} -bail :memory:
                    ".load mod_spatialite"
            RESULT_VARIABLE SPATIALITE_PROBE
            OUTPUT_QUIET ERROR_QUIET)
        set(SPATIALITE_MISSING "sqlite3 could not load mod_spatialite")
    endif()
    if(SPATIALITE_PROBE STREQUAL "0")
        add_test(NAME test_spatialite
            COMMAND ${SQLITE3_EXECUTABLE} -bail :memory:
                    ".read ${TEST_DIR}/setup.sql"
                    ".read ${TEST_DIR}/spatialite.sql"
                    ".read ${TEST_DIR}/check.sql"
            WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
        list(APPEND TEST_NAMES test_spatialite)
    elseif(REQUIRE_SPATIALITE)
        message(FATAL_ERROR "REQUIRE_SPATIALITE is on, but "
                            "${SPATIALITE_MISSING}")
    else()
        message(STATUS "The SpatiaLite tests are disabled, as "
                       "${SPATIALITE_MISSING}")
    endif()
    if(ENABLE_UBSAN)
        set_tests_properties(${TEST_NAMES} PROPERTIES
            ENVIRONMENT "UBSAN_OPTIONS=print_stacktrace=1")
    endif()
else()
    message(WARNING "sqlite3 was not detected, so tests are disabled")
endif()

# Fuzzers. Each SQL function, scalar or table-valued, has a fuzzer of its own,
# named fuzzer_<function>, built from fuzzers/fuzzer.c. See that file.
set(FUZZER_FUNCTIONS
    # Indexing
    h3_latlng_to_cell h3_latlng_to_cell_string h3_cell_to_lat h3_cell_to_lng
    h3_cell_to_boundary_wkt h3_cell_to_boundary_geojson h3_cell_to_boundary_wkb
    h3_cell_to_boundary_spatialite h3_cell_to_boundary_gpkg
    h3_cell_to_latlng_wkt h3_cell_to_latlng_geojson h3_cell_to_latlng_wkb
    h3_cell_to_latlng_spatialite h3_cell_to_latlng_gpkg
    # Inspection
    h3_get_resolution h3_get_base_cell_number h3_get_index_digit
    h3_construct_cell h3_construct_cell_string h3_string_to_h3
    h3_h3_to_string h3_is_valid_cell h3_is_valid_index h3_is_res_class_iii
    h3_is_pentagon h3_max_face_count h3_get_icosahedron_faces
    # Hierarchy
    h3_cell_to_parent h3_cell_to_center_child h3_cell_to_children_size
    h3_cell_to_child_pos h3_child_pos_to_cell h3_cell_to_children
    h3_compact_cells h3_uncompact_cells
    # Traversal
    h3_grid_distance h3_are_neighbor_cells h3_cell_to_local_i
    h3_cell_to_local_j h3_local_ij_to_cell h3_grid_disk
    h3_grid_disk_distances h3_grid_ring h3_grid_path_cells
    # Regions
    h3_polygon_wkt_to_cells h3_polygon_wkt_to_cells_string
    h3_polygon_wkt_to_cells_experimental
    h3_polygon_wkt_to_cells_experimental_string
    h3_polygon_geojson_to_cells h3_polygon_geojson_to_cells_string
    h3_polygon_geojson_to_cells_experimental
    h3_polygon_geojson_to_cells_experimental_string
    h3_cells_to_multi_polygon_wkt h3_cells_to_multi_polygon_geojson
    # Directed edges
    h3_cells_to_directed_edge h3_is_valid_directed_edge
    h3_get_directed_edge_origin h3_get_directed_edge_destination
    h3_reverse_directed_edge h3_directed_edge_to_boundary_wkt
    h3_directed_edge_to_boundary_geojson h3_directed_edge_to_boundary_wkb
    h3_directed_edge_to_boundary_spatialite h3_directed_edge_to_boundary_gpkg
    h3_origin_to_directed_edges
    h3_directed_edge_to_cells
    # Vertexes
    h3_cell_to_vertex h3_vertex_to_lat h3_vertex_to_lng h3_is_valid_vertex
    h3_vertex_to_latlng_wkt h3_vertex_to_latlng_geojson h3_vertex_to_latlng_wkb
    h3_vertex_to_latlng_spatialite h3_vertex_to_latlng_gpkg
    h3_cell_to_vertexes h3_edge_to_vertexes
    # Measurement
    h3_cell_area h3_edge_length h3_get_hexagon_area_avg
    h3_get_hexagon_edge_length_avg h3_great_circle_distance
    # Miscellaneous
    h3_get_num_cells h3_res0_cell_count h3_pentagon_count h3_degs_to_rads
    h3_rads_to_degs h3_get_res0_cells h3_get_res0_cells_string
    h3_get_pentagons h3_get_pentagons_string h3_version)

if(BUILD_FUZZERS OR ENABLE_LIBFUZZER)
    # The fuzzers link the extension's code in, rather than loading it, so it
    # is built again with the fuzzers' flags.
    set(FUZZER_FLAGS ${SANITIZER_FLAGS})
    set(FUZZER_LINK_FLAGS ${SANITIZER_FLAGS})
    if(ENABLE_LIBFUZZER)
        if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            message(FATAL_ERROR "ENABLE_LIBFUZZER needs clang")
        endif()
        # H3 is not instrumented, as it is also linked into the extension that
        # the other tests load, and is fuzzed by its own project.
        set(LIBFUZZER_SANITIZERS address,undefined)
        # Assertions are kept in any build type, as an assertion that fails
        # is a bug for the fuzzer to find, such as reaching a path that is
        # marked as unreachable
        set(FUZZER_FLAGS -fsanitize=fuzzer-no-link,${LIBFUZZER_SANITIZERS}
            -fno-sanitize-recover=all -fno-omit-frame-pointer -g -UNDEBUG)
        set(FUZZER_LINK_FLAGS -fsanitize=fuzzer,${LIBFUZZER_SANITIZERS})
    endif()
    # An object library, so that each fuzzer links every object, including
    # allocator.c, which only H3 calls
    add_library(h3ext_fuzz OBJECT ${LIB_SOURCE_FILES})
    target_include_directories(h3ext_fuzz PRIVATE ${SQLite3_INCLUDE_DIRS})
    target_link_libraries(h3ext_fuzz PUBLIC h3_vendored)
    if(UNIX)
        target_link_libraries(h3ext_fuzz PUBLIC m)
    endif()
    if(FUZZER_FLAGS)
        target_compile_options(h3ext_fuzz PRIVATE ${FUZZER_FLAGS})
    endif()

    # The code that every fuzzer shares, built once: decoding the input into
    # arguments, and the guards against inputs that H3 is too slow on
    add_library(h3ext_fuzz_support OBJECT
        fuzzers/arguments.c fuzzers/arguments.h
        fuzzers/guards.c fuzzers/guards.h)
    target_link_libraries(h3ext_fuzz_support PUBLIC h3_vendored
        SQLite::SQLite3)
    if(UNIX)
        target_link_libraries(h3ext_fuzz_support PUBLIC m)
    endif()

    set(FUZZER_TARGETS "")
    foreach(function ${FUZZER_FUNCTIONS})
        set(fuzzer fuzzer_${function})
        add_executable(${fuzzer} fuzzers/fuzzer.c)
        target_compile_definitions(${fuzzer} PRIVATE
            FUZZ_FUNCTION="${function}"
            $<$<BOOL:${ENABLE_LIBFUZZER}>:H3EXT_LIBFUZZER>)
        target_link_libraries(${fuzzer} PRIVATE h3ext_fuzz h3ext_fuzz_support
            SQLite::SQLite3)
        list(APPEND FUZZER_TARGETS ${fuzzer})
    endforeach()
    foreach(target h3ext_fuzz_support ${FUZZER_TARGETS})
        if(FUZZER_FLAGS)
            target_compile_options(${target} PRIVATE ${FUZZER_FLAGS})
        endif()
        if(NOT MSVC)
            target_compile_options(${target} PRIVATE -Wall)
            if(WARNINGS_AS_ERRORS)
                target_compile_options(${target} PRIVATE -Werror)
            endif()
        endif()
    endforeach()
    foreach(fuzzer ${FUZZER_TARGETS})
        if(FUZZER_FLAGS)
            target_link_options(${fuzzer} PRIVATE ${FUZZER_LINK_FLAGS})
        endif()
    endforeach()
    add_custom_target(fuzzers DEPENDS ${FUZZER_TARGETS})

    # Run each fuzzer briefly as a test: without libFuzzer on its fixed set
    # of inputs, with libFuzzer for a fixed number of runs.
    foreach(function ${FUZZER_FUNCTIONS})
        set(fuzzer fuzzer_${function})
        if(ENABLE_LIBFUZZER)
            set(FUZZER_ARGS -runs=2000 -seed=1)
        else()
            set(FUZZER_ARGS "")
        endif()
        add_test(NAME test_${fuzzer}
            COMMAND ${TEST_WRAPPER} $<TARGET_FILE:${fuzzer}> ${FUZZER_ARGS})
        list(APPEND TEST_NAMES test_${fuzzer})
    endforeach()

    # Check that every SQL function of the extension has a fuzzer, and that
    # every fuzzer is for one of them
    if(SQLITE3_EXECUTABLE)
        set(FUZZER_FUNCTIONS_FILE
            "${CMAKE_CURRENT_BINARY_DIR}/fuzzer_functions.txt")
        list(JOIN FUZZER_FUNCTIONS "\n" FUZZER_FUNCTIONS_TEXT)
        file(WRITE "${FUZZER_FUNCTIONS_FILE}" "${FUZZER_FUNCTIONS_TEXT}\n")
        add_test(NAME test_fuzzers_cover_functions
            COMMAND ${CMAKE_COMMAND}
                    -DSQLITE3_EXECUTABLE=${SQLITE3_EXECUTABLE}
                    "-DTEST_WRAPPER=${TEST_WRAPPER}"
                    -DFUZZER_FUNCTIONS_FILE=${FUZZER_FUNCTIONS_FILE}
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/fuzzers/check_functions.cmake
            WORKING_DIRECTORY $<TARGET_FILE_DIR:h3ext>)
    endif()
    if(ENABLE_UBSAN AND TEST_NAMES)
        set_tests_properties(${TEST_NAMES} PROPERTIES
            ENVIRONMENT "UBSAN_OPTIONS=print_stacktrace=1")
    endif()
endif()

# Coverage report, for Debug builds with gcc and lcov:
#   cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON ..
#   make coverage
if(ENABLE_COVERAGE)
    # Do not require branch coverage for assertions
    set(LCOV_ARGS --rc branch_coverage=1
        --rc "lcov_excl_br_line=LCOV_EXCL_BR_LINE|assert\\(")
    set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_CLEAN_FILES
        coverage.info coverage.cleaned.info coverage)
    add_custom_target(coverage
        COMMAND lcov ${LCOV_ARGS} --directory . --zerocounters
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        COMMAND lcov ${LCOV_ARGS} --directory . --capture
                --output-file coverage.info
        COMMAND lcov ${LCOV_ARGS} --extract coverage.info
                "${CMAKE_CURRENT_SOURCE_DIR}/src/*"
                --output-file coverage.cleaned.info
        COMMAND genhtml --branch-coverage -o coverage coverage.cleaned.info
                --title "h3-sqlite3 coverage"
        DEPENDS h3ext
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Running tests and generating the coverage report"
        VERBATIM)
    # Build the programs that the tests run, which the extension does not
    # depend on, so that `make coverage` works without building all first
    foreach(target oom boundaries fuzzers)
        if(TARGET ${target})
            add_dependencies(coverage ${target})
        endif()
    endforeach()
endif()

# TODO: Installation
