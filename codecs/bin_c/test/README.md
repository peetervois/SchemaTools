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
```

The CMake target runs `bin_c_test` after linking and invokes `lcov` to write coverage
output under `reports/`, so `lcov` must be installed. The configured target currently
compiles `test_buf.c`, `test_flater.c` and `testmain.c`; `test_simple_tlv.c` is present but
is not yet part of that target.

Lean-format tests should cover all four LC forms, canonical and overflowing
variable-length integers, zero-length TLV values, balanced and truncated collections,
the optional root TE, and the rule that responses are appended to separate output
buffers instead of rewriting the input in place.
