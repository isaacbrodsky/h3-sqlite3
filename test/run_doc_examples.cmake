# Copyright 2026 Isaac Brodsky
#
# Runs the examples in the Markdown files of DOCS_DIR and checks that each one
# prints what the documentation says it does. An example is a code block that
# starts with a line of ```sqlite, such as
#
#   select h3_get_resolution('8928308280fffff');
#   -- 9
#
# A line that starts with `-- ` is a line of expected output. Every other line
# is SQL. All the output of a block is compared with all its expected lines.
#
# Run from the directory that holds the extension:
#
#   cmake -DSQLITE3_EXECUTABLE=sqlite3 -DDOCS_DIR=../docs/api \
#       -P run_doc_examples.cmake
#
# TEST_WRAPPER is an optional command to run sqlite3 under, such as valgrind.

cmake_minimum_required(VERSION 3.20)

# CMake lists are split at semicolons and treat square brackets specially, and
# SQL and JSON are full of both. They are swapped for control characters while
# text is handled as a list of lines.
string(ASCII 1 SEMICOLON)
string(ASCII 2 OPEN_BRACKET)
string(ASCII 3 CLOSE_BRACKET)

# Sets `out` to the lines of `text` as a list. Each line is prefixed with `|`
# so that empty lines are kept.
function(to_lines text out)
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE ";" "${SEMICOLON}" text "${text}")
    string(REPLACE "[" "${OPEN_BRACKET}" text "${text}")
    string(REPLACE "]" "${CLOSE_BRACKET}" text "${text}")
    string(REPLACE "\n" ";|" text "|${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets `out` to a line from to_lines as it was in the text.
function(from_line line out)
    string(SUBSTRING "${line}" 1 -1 line)
    string(REPLACE "${SEMICOLON}" ";" line "${line}")
    string(REPLACE "${OPEN_BRACKET}" "[" line "${line}")
    string(REPLACE "${CLOSE_BRACKET}" "]" line "${line}")
    set(${out} "${line}" PARENT_SCOPE)
endfunction()

file(GLOB files "${DOCS_DIR}/*.md")
list(SORT files)
set(count 0)
set(failed 0)
foreach(file IN LISTS files)
    get_filename_component(name "${file}" NAME)
    file(READ "${file}" content)
    to_lines("${content}" lines)

    # The SQL of every block in the file, and the output expected from it.
    # Each block starts by printing a marker that says where the block is, so
    # that a difference can be reported against the block it is in.
    set(sql ".load ./libh3ext\n")
    set(expected "")
    set(in_block 0)
    set(number 0)
    foreach(line IN LISTS lines)
        from_line("${line}" line)
        math(EXPR number "${number} + 1")
        if(NOT in_block)
            if(line STREQUAL "```sqlite")
                set(in_block 1)
                math(EXPR count "${count} + 1")
                string(APPEND sql ".print @@ ${name}:${number}\n")
                string(APPEND expected "@@ ${name}:${number}\n")
            endif()
        elseif(line STREQUAL "```")
            set(in_block 0)
        elseif(line MATCHES "^-- (.*)$")
            string(APPEND expected "${CMAKE_MATCH_1}\n")
        else()
            string(APPEND sql "${line}\n")
        endif()
    endforeach()

    file(WRITE doc_examples_input.sql "${sql}")
    execute_process(
        COMMAND ${TEST_WRAPPER} "${SQLITE3_EXECUTABLE}" -bail :memory:
        INPUT_FILE doc_examples_input.sql
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error)
    file(REMOVE doc_examples_input.sql)
    if(NOT result EQUAL 0)
        math(EXPR failed "${failed} + 1")
        string(STRIP "${error}" error)
        message("FAIL: ${name}: sqlite3 exited with: ${result}\n  ${error}")
        continue()
    endif()

    # Report the first line that differs, and the block it is in
    string(STRIP "${output}" output)
    string(STRIP "${expected}" expected)
    to_lines("${output}" output_lines)
    to_lines("${expected}" expected_lines)
    list(LENGTH output_lines output_length)
    list(LENGTH expected_lines expected_length)
    set(length ${output_length})
    if(expected_length GREATER length)
        set(length ${expected_length})
    endif()
    set(block "${name}")
    math(EXPR last "${length} - 1")
    foreach(i RANGE ${last})
        set(got "|(no more output)")
        set(want "|(no more output)")
        if(i LESS output_length)
            list(GET output_lines ${i} got)
        endif()
        if(i LESS expected_length)
            list(GET expected_lines ${i} want)
        endif()
        from_line("${got}" got)
        from_line("${want}" want)
        if(NOT got STREQUAL want)
            math(EXPR failed "${failed} + 1")
            message("FAIL: ${block}\n  got: ${got}\n  expected: ${want}")
            break()
        endif()
        if(want MATCHES "^@@ (.*)$")
            set(block "${CMAKE_MATCH_1}")
        endif()
    endforeach()
endforeach()

message("${count} documentation examples, ${failed} files failed")
if(failed GREATER 0 OR count EQUAL 0)
    message(FATAL_ERROR "Documentation examples failed")
endif()
