# Python 3 simple-TLV codec

`src/codec.py` is a dependency-free Python 3 implementation of the lean simple-TLV
binary codec. It follows the data mapping used by the JavaScript codec and accepts a
generated `tschema_*_schema.json` flat-tree file (as a list, or as `{"schema": [...]}`).

```python
from src.codec import decode, encode

message = encode(schema, [{"info": {"name": "device", "blob": b"abc"}}])
values = decode(schema, message)
```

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

Generate a schema and run the tests from the project root:

```sh
./codecs/bin_py3/test/run_tests.sh
```
