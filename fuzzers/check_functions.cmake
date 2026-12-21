# Copyright 2026 Isaac Brodsky
#
# Checks that the fuzzers are for exactly the SQL functions of the extension:
# that each scalar and table-valued function has one, and that none is for a
# function that no longer exists. FUZZER_FUNCTIONS_FILE lists the functions
# that have fuzzers, one to a line.
#
# Run from the directory that holds the extension, which in a build out of the
# source tree is not the directory that holds this script:
#
#   cmake -DSQLITE3_EXECUTABLE=sqlite3 \
#       -DFUZZER_FUNCTIONS_FILE=fuzzer_functions.txt \
#       -P /path/to/h3-sqlite3/fuzzers/check_functions.cmake
#
# TEST_WRAPPER is an optional command to run sqlite3 under, such as valgrind.

cmake_minimum_required(VERSION 3.20)

# An empty startup file in place of ~/.sqliterc, whose settings, such as
# .headers on, would change the output
get_filename_component(list_file "${FUZZER_FUNCTIONS_FILE}" ABSOLUTE)
get_filename_component(directory "${list_file}" DIRECTORY)
set(init_file "${directory}/check_functions_init.sql")
file(WRITE "${init_file}" "")

execute_process(
    COMMAND ${TEST_WRAPPER} ${SQLITE3_EXECUTABLE} -init ${init_file} -bail
            :memory:
            ".load ./libh3ext"
            "select name from pragma_function_list where name glob 'h3_*' union select name from pragma_module_list where name glob 'h3_*' order by 1;"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Listing the functions failed: ${error}")
endif()
string(REPLACE "\r" "" output "${output}")
string(REPLACE "\n" ";" functions "${output}")
list(REMOVE_ITEM functions "")
list(REMOVE_DUPLICATES functions)

file(STRINGS "${FUZZER_FUNCTIONS_FILE}" fuzzed)

set(missing ${functions})
list(REMOVE_ITEM missing ${fuzzed})
set(extra ${fuzzed})
list(REMOVE_ITEM extra ${functions})
if(missing OR extra)
    message(FATAL_ERROR
        "The fuzzers do not match the functions of the extension. "
        "Add or remove names in FUZZER_FUNCTIONS in CMakeLists.txt.\n"
        "Functions without a fuzzer: ${missing}\n"
        "Fuzzers without a function: ${extra}")
endif()
list(LENGTH functions count)
message(STATUS "Each of the ${count} functions has a fuzzer")
