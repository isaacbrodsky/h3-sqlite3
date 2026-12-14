# Quick start

This page takes you from the source to running H3 functions in SQLite, from the `sqlite3` shell or from Python.

## Build the extension

There are no prebuilt binaries, so you build the extension yourself. You need CMake, a C compiler, Git and the SQLite development headers (`libsqlite3-dev` on Debian like systems).

```bash
git clone https://github.com/isaacbrodsky/h3-sqlite3
cd h3-sqlite3
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The result is an extension file in the `build` directory:

| Platform | File |
| --- | --- |
| Linux | `build/libh3ext.so` |
| macOS | `build/libh3ext.dylib` |
| Windows (MSVC) | `build/Release/h3ext.dll` |

You can copy this file into your application. Don't rename it: SQLite works out which function to call in an extension from the name of the file, so a renamed file fails to load with an error such as `undefined symbol: sqlite3_renamed_init`. If you do need another name, name the function to call, `sqlite3_hext_init`, as a second argument when you load the file. In the `sqlite3` shell that is `.load ./renamed sqlite3_hext_init`.

## Load it in the sqlite3 shell

Start `sqlite3` in the directory that contains the extension and load it with `.load`. You can leave out the file extension:

```sqlite
.load ./libh3ext
select h3_h3_to_string(h3_latlng_to_cell(37.7759, -122.4180, 9));
```

This prints `8928308280fffff`, the resolution 9 cell that contains that point in San Francisco.

On Windows the file is named `h3ext`, so use `.load ./h3ext`.

The `sqlite3` that comes with macOS cannot load extensions. Install another one, for example with `brew install sqlite`, and run that.

## Load it in Python

The `sqlite3` module in the Python standard library can load the extension. Extension loading is off by default and has to be turned on for the connection first:

```python
import sqlite3

db = sqlite3.connect(":memory:")
db.enable_load_extension(True)
db.load_extension("./libh3ext")
db.enable_load_extension(False)

(cell,) = db.execute(
    "select h3_h3_to_string(h3_latlng_to_cell(?, ?, ?))",
    (37.7759, -122.4180, 9),
).fetchone()
print(cell)  # 8928308280fffff
```

Some builds of Python, including the one that comes with macOS, are compiled without support for loading extensions. In those, the connection has no `enable_load_extension` method, and you need a different Python, such as one from Homebrew or python.org.

The extension is loaded into one connection. Load it again in each new connection that uses H3 functions.

## First queries

A cell is a 64 bit integer. The functions accept cells either as `INTEGER` or as hexadecimal `TEXT`, which is the form most other H3 tools show. A function that makes a cell from other values, such as `h3_latlng_to_cell`, returns `INTEGER`. Use `h3_h3_to_string` to turn it into text.

```sqlite
select h3_latlng_to_cell(37.7759, -122.4180, 9);
-- 617700169958293503

select h3_h3_to_string(617700169958293503);
-- 8928308280fffff
```

Latitude and longitude are in degrees, with latitude first. To get the center of a cell:

```sqlite
select h3_cell_to_lat('8928308280fffff'), h3_cell_to_lng('8928308280fffff');
-- 37.7767023494357|-122.418459323183
```

To get the resolution of a cell, and the larger cell that contains it at resolution 5. A function that is given a cell returns cells in the same form, here `TEXT`:

```sqlite
select h3_get_resolution('8928308280fffff');
-- 9

select h3_cell_to_parent('8928308280fffff', 5);
-- 85283083fffffff
```

To get the outline of a cell for a map as WKT, or as GeoJSON with `h3_cell_to_boundary_geojson`:

```sqlite
select h3_cell_to_boundary_wkt('8928308280fffff');
-- POLYGON((-122.417199718417 37.7751977828934,-122.416128357793 37.7768804484023, ...
```

A call that H3 rejects fails the query, with a message that starts with the name of the function:

```sqlite
select h3_latlng_to_cell(37.7759, -122.4180, 16);
-- Runtime error: h3_latlng_to_cell: Resolution argument was outside of acceptable range
```

## Next steps

The [H3 documentation](https://h3geo.org/docs/) explains cells, resolutions and the rest of the grid system.
