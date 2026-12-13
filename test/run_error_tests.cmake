# Copyright 2026 Isaac Brodsky
#
# Runs the statements in ERRORS_FILE and checks that each one fails with the
# message it expects. A line of the file has the form
#
#   <one sql statement> -- expect: <text the error message must contain>
#
# Blank lines and lines that start with `--` are comments. Any other line that
# does not have an `-- expect:` part is reported as a failure. A statement must
# not contain square brackets, because of how CMake splits the file into lines.
#
# Run from the directory that holds the extension:
#
#   cmake -DSQLITE3_EXECUTABLE=sqlite3 -DERRORS_FILE=errors/hierarchy.sql \
#       -P run_error_tests.cmake
#
# TEST_WRAPPER is an optional command to run sqlite3 under, such as valgrind.
# sqlite3 exits with 1 when a statement fails. Any other result, such as the
# exit code of a wrapper that found a memory error, or a crash, is a failure.

file(STRINGS "${ERRORS_FILE}" lines)
set(count 0)
set(failed 0)
foreach(line IN LISTS lines)
    # Comments
    if(line MATCHES "^[ \t]*(--.*)?$")
        continue()
    endif()
    if(NOT line MATCHES "^(.+) -- expect: (.+)$")
        math(EXPR failed "${failed} + 1")
        message("FAIL: not a comment and has no `-- expect:` part:\n  ${line}")
        continue()
    endif()
    set(sql "${CMAKE_MATCH_1}")
    set(expected "${CMAKE_MATCH_2}")
    math(EXPR count "${count} + 1")
    execute_process(
        COMMAND ${TEST_WRAPPER} "${SQLITE3_EXECUTABLE}" :memory:
                ".load ./libh3ext" "${sql}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error)
    string(STRIP "${output}" output)
    string(STRIP "${error}" error)
    string(FIND "${error}" "${expected}" position)
    if(result EQUAL 0)
        math(EXPR failed "${failed} + 1")
        message("FAIL: ${sql}\n  did not fail, and returned: ${output}")
    elseif(NOT result EQUAL 1)
        math(EXPR failed "${failed} + 1")
        message("FAIL: ${sql}\n  exited with: ${result}\n  ${error}")
    elseif(position EQUAL -1)
        math(EXPR failed "${failed} + 1")
        message("FAIL: ${sql}\n  got: ${error}\n  expected: ${expected}")
    endif()
endforeach()

message("${count} error tests, ${failed} failed")
if(failed GREATER 0 OR count EQUAL 0)
    message(FATAL_ERROR "Error tests failed")
endif()
