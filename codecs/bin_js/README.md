# JavaScript simple-TLV codec

This codec converts the lean simple-TLV binary format described in
[`../README.md`](../README.md) to and from JSON-shaped data described by a generated
flat schema. It is dependency-free and works in Node.js or in a browser by directly
including `src/codec.js` with a `<script>` tag.

## Schema generation

Generate the JSON schema beside the test schema or in another output directory:

```sh
python3 schemacheck.py --json full codecs/bin_c/test/device_info.schema \
    --out-path codecs/bin_js/test/
```

The output is named `tschema_<schema-name>_schema.json`. Descriptions are included with
`--json full`; use `--json no-desc` to omit them. The rows have the same `item`, `name`,
`type`, `sub`, `next`, and optional `desc` fields as generated PHP schemas.

## API

Node.js uses CommonJS:

```js
const codec = require('./src/codec.js');
const schema = require('./test/tschema_device_info_schema.json');
const message = codec.encode(schema, [{ info: { name: 'device' } }]);
const values = codec.decode(schema, message);
```

The binary argument and result are `Uint8Array` values. `decode()` returns a root JSON
array. A COLLECTION is an object; a VARIADIC is an ordered array containing flag names
or anonymous one-entry objects. BLOB values are arrays of byte numbers. Collection
members are optional and may occur in any order, while variadic order is preserved.

In a browser, include `src/codec.js` directly and use the same API through
`window.TschCodec.decode()` and `window.TschCodec.encode()`.

Schemas use `UINT8`–`UINT64` and `SINT8`–`SINT64`; these widths constrain values while
the TV wire representation stays variable-length. Out-of-range values clamp. Pass
`{strict: true}` as the third argument to make the built-in policy veto clamps, or pass
`{errorCallback(reason, details) { ... }}` for application policy. The callback may
delegate to `permissiveErrorCallback` or `strictErrorCallback`; exceptions propagate.
Unknown binary items are reported and skipped. Collection duplicates are accepted by
the permissive default and skipped when strict policy confirms them. Variadic
duplicates are valid. Malformed messages and invalid known values return `null`.

Schemas use explicit `FLOAT32` and `FLOAT64` types. Encoding always uses the declared
four- or eight-byte width. Decoding accepts either finite wire width for schema-evolution
support; NaN items are skipped and infinities clamp to the corresponding finite limit.
Writing false to a `FLAG` reports `FLAG_FALSE_OMITTED` and omits the item; permissive
policy succeeds while strict policy vetoes it.

Run the included test script with:

```sh
./codecs/bin_js/test/run_tests.sh
```
