# Development

This page covers testing, fuzzing, coverage and formatting. To build the extension, see the [README](https://github.com/isaacbrodsky/h3-sqlite3/blob/master/README.md).

## Test

Install `sqlite3` on Debian like systems, then in the build directory run:

```bash
ctest --output-on-failure
```

Tests are in [test](https://github.com/isaacbrodsky/h3-sqlite3/tree/master/test). The examples in the function reference in `docs/api` are also run as a test, and have to print the output that follows them.

The tests of the binary geometries against SpatiaLite are run only if `sqlite3` can load `mod_spatialite` (`libsqlite3-mod-spatialite` on Debian like systems). Add `-DREQUIRE_SPATIALITE=ON` to the `cmake` command to fail instead of leaving them out.

To run the tests under a memory or undefined behavior checker, add one of these to the `cmake` command, then build and run `ctest` as usual:

* `-DENABLE_UBSAN=ON` builds the extension and H3 with UBSan.
* `-DENABLE_ASAN=ON` builds the extension and H3 with ASan. This needs `gcc` on Linux.
* `-DENABLE_VALGRIND=ON` runs the tests under Valgrind, which also checks for leaks.

## Coverage

For a coverage report, which needs `gcc` and `lcov`:

```bash
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON ..
make coverage
```

## Fuzzing

There is a fuzzer for each SQL function, in [fuzzers](https://github.com/isaacbrodsky/h3-sqlite3/tree/master/fuzzers). Each one is built from `fuzzers/fuzzer.c`, which calls the function once for each input. `fuzzers/arguments.c` decodes the input into the arguments of the call, and `fuzzers/guards.c` skips the inputs that H3 is too slow on, until H3 is fixed. By default the fuzzers are built without a fuzzing engine, and tested on a fixed set of inputs.

To fuzz with [libFuzzer](https://llvm.org/docs/LibFuzzer.html) (install `libclang-rt-dev` on Debian) build in a directory of its own, as CMake keeps the compiler that a build directory was first set up with:

```bash
mkdir build-fuzz
cd build-fuzz
CC=clang cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_LIBFUZZER=ON ..
make fuzzers
./fuzzer_h3_grid_disk -max_total_time=60
```

When building with ENABLE_LIBFUZZER off, the fuzzer programs run the files on its command line as inputs, which is used to debug inputs that libFuzzer found to fail.

## Formatting

The source should be formatted with `clang-format` 23.
