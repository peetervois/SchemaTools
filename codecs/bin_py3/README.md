# Python 3 simple-TLV codec

`src/codec.py` is a dependency-free Python 3 implementation of the lean simple-TLV
binary codec. It follows the data mapping used by the JavaScript codec and accepts a
generated `tschema_*_schema.json` flat-tree file (as a list, or as `{"schema": [...]}`).

## Contents

- [API](#api)
- [Data types and validation](#data-types-and-validation)
- [Relationship between TLV and Python data](#relationship-between-tlv-and-python-data)
	- [FLAG in variadics and collections](#flag-in-variadics-and-collections)
	- [VARIADIC](#variadic)
	- [COLLECTION](#collection)
	- [Simple sequences](#simple-sequences)
- [Tests](#tests)

## API

```python
from src.codec import decode, encode

message = encode(schema, [{"info": {"name": "device", "blob": b"abc"}}])
values = decode(schema, message)
```

## Data types and validation

The root message and `VARIADIC` values are ordered Python lists. A `COLLECTION` is a
dictionary, a flag is represented by its schema name in a variadic (or `True` in a
collection), and a `BLOB` is native `bytes`. UTF-8 uses replacement decoding for
invalid byte sequences. Numeric values use Python `int` and `float`. Integer schemas
use `UINT8`–`UINT64` and `SINT8`–`SINT64`; the width constrains values without changing
the variable-length TV wire form. `FLOAT32` emits
four bytes and `FLOAT64` emits eight; NaN items are omitted and infinities clamp to the
relevant finite limit. Invalid types, unknown fields, malformed messages, and invalid
blob values return `None`. Unknown binary items are reported and skipped. Permissive
collection decoding accepts duplicates (the last dictionary value is effective), while
strict policy reports and skips a confirmed duplicate. Variadic order and duplicates
are preserved. Non-canonical
VLUINT encodings are accepted, and a root TE may be omitted at the exact end of the
input buffer.

`encode()` and `decode()` accept `strict=True` or an `error_callback` callable after
their required arguments. Integer overflow clamps; strict policy veto returns `None`,
while permissive policy uses the clamp. Callback exceptions propagate unchanged.
Writing false to a `FLAG` reports and omits it.

TL (`01 VLUINT(length)`) is a wire control rather than a schema or Python value. The
decoder validates its same-scope endpoint, reports `INVALID_TL_HINT` when invalid, and
continues safely through covered items without adding TL to the returned structure.
`encode_tl(length)` returns canonical TL bytes. Supply `width` to reserve an exact-width
value, then use `patch_tl(bytearray, value_offset, width, length)` to patch it in place
without resizing the bytearray.

## Relationship between TLV and Python data

The binary message carries numeric tags and values, while Python data carries schema
names and native values. The generated flat-tree schema provides the relationship
between them. Python data does not contain the TLV form, tag number, value length or
`TE`; the codec obtains or produces those from the schema and the Python container in
which an item appears.

The primitive representations are:

| Schema type | TLV form | Python representation |
| --- | --- | --- |
| `FLAG` | TF: tag only | A name string in a `VARIADIC`, or a dictionary entry with value `True` in a `COLLECTION` |
| `BOOL` | TV | Python `bool`; the encoder writes 0 or 1 and the decoder treats any non-zero value as true |
| `UINT8`–`UINT64` | TV with unsigned VLUINT | Non-negative Python `int` |
| `SINT8`–`SINT64` | TV with signed VLUINT | Python `int` |
| `FLOAT32`, `FLOAT64` | TLV containing four or eight little-endian bytes | Python `float` |
| `UTF8` | TLV containing UTF-8 bytes | Python `str` |
| `BLOB` | TLV containing arbitrary bytes | Python `bytes` |

Python integers have arbitrary precision, but the schema width still sets the clamping
range. A finite `float` supplied for an integer schema type is truncated toward zero.
Encoding also accepts `bytearray` and `memoryview` for BLOB values; decoding always
returns immutable `bytes`.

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

The corresponding Python value is a root list containing a one-entry dictionary:

```python
data = [
    {"sample": {
        "enabled": True,
        "ready": True,
        "count": 300,
        "delta": -2,
        "title": "Hi",
        "payload": bytes.fromhex("0010ff"),
    }},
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
present FLAG decodes to its schema name, so repeated flags remain distinct ordered
items:

```python
["active", "active", "active"]
```

In a `COLLECTION`, the same wire item becomes a dictionary entry:

```python
{"enabled": True}
```

An absent FLAG produces neither a list entry nor a dictionary entry; it does not decode
as `False`. When encoding, an entry such as `{"enabled": False}` invokes
`FLAG_FALSE_OMITTED`. Permissive policy omits the TF item and continues. Strict policy
vetoes it and `encode()` returns `None`.

### VARIADIC

A `VARIADIC` becomes an ordered Python list. Each FLAG is represented directly by its
name. Every other primitive or scoped item is represented by a dictionary with exactly
one entry. Items may repeat, and their order is preserved.

For this schema:

```text
events : VARIADIC = 2
    active : FLAG = 1
    ok : BOOL = 2
    value : SINT16 = 3
:END
```

the Python and binary representations are:

```python
data = [
    {"events": [
        "active",
        {"ok": False},
        {"value": -2},
        "active",
    ]},
]
```

```text
0b 04 0900 0d7e 04 00 00
```

`0b` opens `events`; the two `04` items are repeated flags. `0900` contains boolean
false and `0d7e` contains signed -2. The final two `00` items close `events` and the
root message.

### COLLECTION

A `COLLECTION` becomes one Python dictionary keyed by schema names. Its scoped children
become nested dictionaries or lists. Members are optional, and dictionary iteration
order has no schema meaning. For example:

```python
data = [
    {"sample": {
        "ready": False,
        "payload": bytes.fromhex("123456"),
    }},
]
```

encodes as:

```text
07 0900 1a03123456 00 00
```

The missing `enabled`, `count`, `delta` and `title` entries produce no binary items.
Unlike a `VARIADIC`, a dictionary cannot preserve duplicate keys. In permissive binary
decoding, a duplicate `COLLECTION` tag replaces the previous dictionary value; strict
policy reports and skips a confirmed duplicate.

### Simple sequences

A declaration such as `[a_sequence] : UINT8 = 20` makes the native value a list,
while each element remains an ordinary tag-20 TV item. In a `COLLECTION`, the
dictionary entry `{"a_sequence": [1, 2]}` accumulates all occurrences in binary
order, even if other members intervene. In a `VARIADIC`,
`[{"a_sequence": [1, 2]}, {"a_bool": False}, {"a_sequence": [3]}]` represents
two runs. Adjacent same-name runs are separated by TL(0), bytes `01 00`, which
remains a delimiter whether or not its skip hint is used. TL inside a nested item
does not split the enclosing run. A sequence of FLAGs contains `True` elements;
a sequence of complex values contains one Python dict/list per occurrence.
An empty list has no wire representation and decodes like an absent member.

## Tests

Generate a schema and run the tests from the project root:

```sh
./codecs/bin_py3/test/run_tests.sh
```
