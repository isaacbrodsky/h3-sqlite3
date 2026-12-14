-- Tests for h3-sqlite3. Run with `ctest`, or run the tests of one group of
-- functions from the directory containing the built extension:
--
--   sqlite3 -bail :memory: ".read test/setup.sql" ".read test/indexing.sql" \
--       ".read test/check.sql"
--
-- This file loads the extension and creates the table that tests add to. There
-- is one file of tests for each source file, and conventions.sql for behavior
-- that all functions share. Statements that are expected to fail are in the
-- errors directory.
--
-- SQLite's math functions, such as pi(), are a build option that some
-- sqlite3 shells are built without, so the tests do not use them.
--
-- Each test inserts a row of (name, actual, expected). A statement that fails
-- outright stops the run because of -bail. check.sql lists the mismatches,
-- and its final statement fails if there were any.

.load ./libh3ext

create temp table results (name text not null, actual, expected);
