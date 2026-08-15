# C codec tests

This directory contains the C iterator, schema-checking and flat-tree tests. The
canonical device-information schema is `device_info.schema`; its generated C files are
`tschema_device_info_schema.h` and `tschema_device_info_schema.c`.

Generate the schema files from the repository root with:

```sh
./schemacheck.py --C=full codecs/bin_c/test/device_info.schema \
    --out-path=codecs/bin_c/test/
```

Configure and build the test executable with:

```sh
cmake -S codecs/bin_c/test -B codecs/bin_c/test/build
cmake --build codecs/bin_c/test/build
ctest --test-dir codecs/bin_c/test/build --output-on-failure -V
```

The target is instrumented with GCC's `--coverage` option. Install `gcovr`, then build
the dedicated coverage target to run the tests and generate an annotated HTML report:

```sh
sudo dnf install gcovr
cmake --build codecs/bin_c/test/build --target coverage
```

Open `codecs/bin_c/test/reports/bin_c_test/index.html` to browse the resulting line,
function and branch coverage. Verbose CTest output (`-V`) also shows the executable’s
internal test count and failure count, in addition to CTest’s one-executable `1/1`
summary. `gcovr` uses the matching GCC `gcov` data and avoids the
format-version mismatch between recent GCC and older `lcov` packages. Ordinary build
and test targets remain available without `gcovr`; only the `coverage` target requires
it. The `testit.sh` helper performs the clean build, test run and HTML generation in one
step. The configured target compiles `test_buf.c`, `test_flater.c`, `test_allitems.c`
and `testmain.c`.

Lean-format tests should cover all four LC forms, canonical and overflowing
variable-length integers, zero-length TLV values, balanced and truncated collections,
the optional root TE, and the rule that responses are appended to separate output
buffers instead of rewriting the input in place.
