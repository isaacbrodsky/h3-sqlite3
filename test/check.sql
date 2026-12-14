-- Reports the tests whose result was not the expected one, and fails if there
-- were any. See setup.sql.

.mode list
select 'FAIL: ' || name || ': got ' || quote(actual) || ', expected ' || quote(expected)
  from results where actual is not expected;
select count(*) || ' tests, ' || sum(actual is not expected) || ' failed' from results;

create temp table all_tests (passed constraint all_tests_passed check (passed));
insert into all_tests select count(*) = 0 from results where actual is not expected;
