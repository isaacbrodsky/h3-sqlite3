-- What the table-valued functions share: how they are called and joined.
--
-- See setup.sql for how these tests are written and run.

-- Table-valued functions in joins, with arguments from another table
create temp table origins (name text, cell);
insert into origins values ('hexagon', '8928308280fffff'), ('pentagon', '8009fffffffffff'), ('none', null);
insert into results values
  ('table function joined to a table', (select group_concat(c) from (select o.name || ':' || count(d.cell) as c from origins as o left join h3_grid_disk(o.cell, 1) as d group by o.name order by 1)), 'hexagon:7,none:0,pentagon:6'),
  ('table function before the table of its argument', (select count(*) from h3_grid_disk(o.cell, 1) as d, origins as o), 13),
  ('table function in a subquery', (select group_concat(name) from origins as o where '89283082803ffff' in (select cell from h3_grid_disk(o.cell, 1))), 'hexagon'),
  ('table function arguments as columns', (select origin || ' ' || k || ' ' || cell from h3_grid_disk('8928308280fffff', 0)), '8928308280fffff 0 8928308280fffff'),
  ('table function arguments by name', (select count(*) from h3_grid_disk where origin = '8928308280fffff' and k = 2), 19),
  ('table function optional argument not given', (select res from h3_cell_to_children('8928308280fffff') limit 1), null),
  ('table function rowid', (select group_concat(rowid) from h3_cell_to_children('8009fffffffffff')), '0,1,2,3,4,5'),
  ('table function result columns', (select group_concat(name) from pragma_table_xinfo('h3_grid_disk_distances') where hidden = 0), 'cell,distance');
