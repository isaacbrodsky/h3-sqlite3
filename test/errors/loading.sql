-- Loading the extension: statements that must fail.
--
-- See ../run_error_tests.cmake for the format.

-- Functions cannot be replaced while a statement is running, so loading the
-- extension again from a statement fails.
select load_extension('./libh3ext') -- expect: error during initialization
