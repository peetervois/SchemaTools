# JavaScript simple-TLV codec

This codec converts the lean simple-TLV binary format described in
[`../README.md`](../README.md) to and from JSON-shaped data described by a generated
flat schema. It is dependency-free and works in Node.js or in a browser by directly
including `src/codec.js` with a `<script>` tag.

## Contents

- [Schema generation](#schema-generation)
- [API](#api)
- [Relationship between TLV and JSON](#relationship-between-tlv-and-json)
	- [FLAG in variadics and collections](#flag-in-variadics-and-collections)
	- [VARIADIC](#variadic)
	- [COLLECTION](#collection)
	- [Simple sequences](#simple-sequences)
- [Tests](#tests)

## Schema generation

Generate the JSON schema beside the test schema or in another output directory:

```sh
python3 schemacheck.py --json full codecs/bin_c/test/device_info.schema \
    --out-path codecs/bin_js/test/
```

The output is named `tschema_<schema-name>_schema.json`. Descriptions are included with
`--json full`; use `--json no-desc` to omit them. The rows have the same `item`, `name`,
`type`, `sub`, `next`, and optional `desc` fields as generated PHP schemas.
An optional `sequence: true` marks a concrete `[name]` sequence member; its `type`
is still the base type.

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

TL (`01 VLUINT(length)`) is a wire control rather than a schema or JSON value. Decoding
validates that it ends at a complete same-scope item boundary, reports
`INVALID_TL_HINT` when it does not, and never adds TL to the returned JSON. Safe decoding
continues through the covered items instead of trusting the hint. `encodeTl(length)`
returns the canonical bytes; `encodeTl(length, width)` returns an exact-width form for
back-patching. `patchTl(binary, valueOffset, width, length)` patches that value in place
without resizing the `Uint8Array`.

## Relationship between TLV and JSON

The binary message carries numeric tags and values, while JSON carries schema names and
values. The generated flat-tree schema provides the relationship between them. JSON does
not contain the TLV form, tag number, value length or `TE`; the codec obtains or produces
those from the schema and the JSON container in which the item appears.

The primitive representations are:

| Schema type | TLV form | JSON representation |
| --- | --- | --- |
| `FLAG` | TF: tag only | A name string in a `VARIADIC`, or a property with value `true` in a `COLLECTION` |
| `BOOL` | TV | JSON boolean `false` or `true`; the encoder writes 0 or 1 and the decoder treats any non-zero value as true |
| `UINT8`–`UINT64` | TV with unsigned VLUINT | JSON number greater than or equal to zero |
| `SINT8`–`SINT64` | TV with signed VLUINT | JSON number |
| `FLOAT32`, `FLOAT64` | TLV containing four or eight little-endian bytes | JSON number |
| `UTF8` | TLV containing UTF-8 bytes | JSON string |
| `BLOB` | TLV containing arbitrary bytes | JSON array of byte numbers from 0 through 255 |

JavaScript represents all integer widths with `Number`. A fractional input to either
integer family is truncated toward zero before encoding, and the schema width sets the
clamping range. `UINT64` and `SINT64` are consequently limited to JavaScript's safe
integer range. `SINT64` supports every integer from `-9007199254740991` through
`9007199254740991`. Encoding or decoding an integer outside the safe range returns
`null` under both permissive and strict policies, including the exactly representable
numbers `-9007199254740992` and `9007199254740992`; these values are neither rounded
nor clamped into the safe range. C, PHP on a 64-bit platform, and Python 3 support
the full signed 64-bit schema range.

For example, consider this schema fragment:

```text
sample : COLLECTION = 1
    enabled : FLAG = 1
    ready : BOOL = 2
    count : UINT16 = 3
    delta : SINT16 = 4
    title : UTF8 = 5
    payload : BLOB = 6
:END
```

The JSON message is an array because the root message is an anonymous `VARIADIC`:

```json
[
  {
    "sample": {
      "enabled": true,
      "ready": true,
      "count": 300,
      "delta": -2,
      "title": "Hi",
      "payload": [0, 16, 255]
    }
  }
]
```

It encodes as the following binary. Spaces separate complete TLV items; bytes inside an
item are kept together:

```text
07 04 0901 0dac02 117e 16024869 1a030010ff 00 00
```

Here `07` opens `sample`, `04` is the `enabled` TF item, `0901` is boolean true,
`0dac02` is unsigned 300, `117e` is signed -2, and the two TLV items contain `"Hi"`
and the three BLOB bytes. The first `00` closes `sample`; the second closes the root
message.

### FLAG in variadics and collections

A FLAG represents presence rather than a stored boolean value. In a `VARIADIC`, a
present FLAG decodes to its schema name so that repeated flags remain distinct ordered
items:

```json
["active", "active", "active"]
```

In a `COLLECTION`, the same wire item becomes an object property:

```json
{"enabled": true}
```

An absent FLAG produces neither an array entry nor an object property; it does not
decode as `false`. When encoding, a one-entry form such as `{"enabled": false}` invokes
`FLAG_FALSE_OMITTED`. Permissive policy omits the TF item and continues. Strict policy
vetoes it and `encode()` returns `null`.

### VARIADIC

A `VARIADIC` becomes an ordered JSON array. Each FLAG is represented directly by its
name. Every other primitive or scoped item is represented by an anonymous object with
exactly one property. Items may repeat, and their order is preserved.

For this schema:

```text
events : VARIADIC = 2
    active : FLAG = 1
    ok : BOOL = 2
    value : SINT16 = 3
:END
```

the JSON and binary representations are:

```json
[
  {
    "events": [
      "active",
      {"ok": false},
      {"value": -2},
      "active"
    ]
  }
]
```

```text
0b 04 0900 0d7e 04 00 00
```

`0b` opens `events`; the two `04` items are repeated flags. `0900` contains boolean
false and `0d7e` contains signed -2. The final two `00` items close `events` and the
root message.

### COLLECTION

A `COLLECTION` becomes one JSON object. Its schema item names become property names and
its scoped children become nested objects or arrays. Members are optional, and their
JSON property order has no schema meaning. For example:

```json
[
  {
    "sample": {
      "ready": false,
      "payload": [18, 52, 86]
    }
  }
]
```

encodes as:

```text
07 0900 1a03123456 00 00
```

The missing `enabled`, `count`, `delta` and `title` properties produce no binary items.
Unlike a `VARIADIC`, a JSON collection cannot preserve duplicate property names.

### Simple sequences

`[a_sequence] : UINT8 = 20` uses repeated ordinary tag-20 TV items. In a
COLLECTION, `{"a_sequence":[1,2]}` gathers all occurrences, even across other
members. In a VARIADIC, `[{"a_sequence":[1,2]}, {"a_bool":false},
{"a_sequence":[3]}]` preserves two separate runs. Consecutive runs with the same
name are separated on the wire by TL(0), `01 00`; a TL delimiter works even when its
skip length is not trusted. A nested member's TL does not split its parent run.
Sequence FLAG values are arrays of `true`, rather than bare name strings. Complex
sequence elements are arrays of objects or arrays according to the base type.
An empty sequence emits no wire items, so an absent member and an empty sequence
have the same binary representation.

## Tests

Run the included test script with:

```sh
./codecs/bin_js/test/run_tests.sh
```
