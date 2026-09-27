# Binary TLV Format

The schema describes the logical structure of a message independently of its encoding.
The same structure can be represented as a binary message, a JSON document or
language-native data such as Python objects. A `COLLECTION` maps naturally to a JSON
object or Python `dict`, while a `VARIADIC` maps to an ordered JSON array or Python
`list`. Primitive schema types map to the corresponding JSON and Python scalar values.

Each codec profile defines details that are not part of the schema language, including
the representation of `BLOB`, flags and values outside the format's native numeric
range. The remainder of this document defines the lean binary TLV codec profile.

The lean binary format has four item forms selected by the two low bits of the encoded
tag:

```
MESSAGE   := ELEMENT* [TE]
ELEMENT   := ITEM | TL
ITEM      := TF | TV | TLV | TC
TF        := VLUTAG((TAG << 2) | 0)
TV        := VLUTAG((TAG << 2) | 1) VLUVALUE
TLV       := VLUTAG((TAG << 2) | 2) VLULENGTH VALUE
TC        := VLUTAG((TAG << 2) | 3) ELEMENT* TE
TE        := VLUTAG(0)
TL        := VLUTAG(1) VLUINT(BLOCK_LENGTH)

VLUTAG    := VLUINT((TAG << 2) | LC)
VLULENGTH := VLUINT(LENGTH)
VALUE     := exactly LENGTH bytes

VLUINT( X )      := VLUINT_BYTE(X,i)* ; i := 0 .. X <= (2^((i+1)*7)-1)
VLUINT_BYTE(X,i) :=  (((X >> (7*i)) & 0x7f) | (X >= 2^((i+1)*7) ? 0x80 : 0))

```

A message is an anonymous variadic containing zero or more items. Every item starts with
`VLUTAG`. Its decoded integer is `TXLC = (TAG << 2) | LC`; the two low bits
select one of the four forms above. `TAG` is not restricted to 30 bits by the wire format,
although an implementation may impose a limit based on its integer type.

`VLUINT` stores seven value bits per byte, least-significant group first. Bit 7 is set
when another byte follows and is clear on the final byte. Encoders shall emit the shortest
possible representation. Decoders shall reject values that overflow their supported
integer type; accepting a longer non-canonical representation is implementation-defined.

`VLUVALUE` depends on the schema type. `UINT` uses `VLUINT`. `BOOL` uses the canonical
values 0 for false and 1 for true. `SINT` uses the corresponding signed representation:
seven-bit groups are emitted least-significant first, bit 6 of the final byte is the sign
bit, and encoding stops when all remaining bits equal that sign bit.

## Collections and values

| Form | Description |
| ---- | ----------- |
| TF | Tag only; represents a `FLAG`. |
| TV | Tag followed by a variable-length `UINT`, `SINT` or `BOOL`. |
| TLV | Tag followed by `VLULENGTH` and exactly that many value bytes. |
| TC | Start of a `COLLECTION` or `VARIADIC`; items continue through `TE`. |
| TE | End of a collection, variadic or explicitly terminated message. |
| TL | Control element whose value is the byte length of a following same-scope block. |

`TL` is the reserved `TAG=0, LC=1` control element (`0x01` followed by a VLUINT). It is
not a schema item, application value, collection or BLOB. Its block starts immediately
after the length value and must end at a same-scope item boundary. The covered bytes may
contain complete nested collections, but must not consume the containing `TE` or end
inside a nested collection. A zero-length block and consecutive TL elements are valid.

Safe decoders consume and validate the covered items normally; they do not trust TL to
skip unvalidated input. A caller that already trusts the message may use a codec's
explicit checked skip operation for navigation. Writers normally use the shortest
VLUINT. A writer may reserve a fixed VLUINT width for TL, initialize it with a
non-canonical zero such as `80 80 00`, and later patch that same field without resizing
it. This fixed-width form is the specific non-canonical encoding permitted for TL.

Because tag zero selects controls in TF and TV forms, schemas must not assign tag zero
to `FLAG`, `BOOL`, `UINT*` or `SINT*`. Tag zero remains valid for TLV-backed types and
for `COLLECTION` or `VARIADIC`; their LC bits distinguish them from TE and TL.

Every `TC` must be closed by a `TE`. A `TE` encountered at the root closes the anonymous
message variadic. The root `TE` is optional when the transport already supplies an exact
message length, but it is recommended for streams because it proves that the producer
completed the message. Reaching the end of a bounded buffer also ends a message, but it
does not close an outstanding `TC`.

| Primitive | Wire form |
| --------- | --------- |
| `FLAG` | TF |
| `BOOL` | TV |
| `UINT` | TV |
| `SINT` | TV |
| `FLOAT32` | TLV |
| `FLOAT64` | TLV |
| `UTF8` | TLV |
| `BLOB` | TLV |
| `COLLECTION` | TC ... TE |
| `VARIADIC` | TC ... TE |
| `MESSAGE` | ... [TE] |

There is no stuffing item. A producer creates a new output message while reading the
input message; it does not erase or resize items in place.

## Simple sequence members

The schema spelling `[name] : TYPE = tag` marks this concrete member as a 0..N
sequence. This is an occurrence modifier, not a new type or wire form. Each element
uses the ordinary tag and LC of `TYPE`; complex elements each have their own TC/TE.
The flat-tree `type` VLUINT stores the base type in bits 0..4 and the sequence bit
in bit 5 (`0x20`); bits 6 and above are reserved. Generated JSON and PHP flat trees
instead carry an optional `sequence: true` field. An implementation that does not
understand the modifier must reject it rather than treat a sequence as a scalar.

In a COLLECTION, all same-tag sequence elements accumulate in encounter order, even
across other members. In a VARIADIC, each contiguous same-tag run is one sequence
occurrence. A different same-scope item (including a schema-unknown skipped item) or
TL ends the run; TL separates even two
adjacent runs with the same tag. TL's length value does not affect this boundary and
the boundary applies whether trusted skipping is enabled or not. TL inside a nested
TC affects only that nested scope. The root message follows VARIADIC rules.

For `[values] : UINT8 = 20` inside a variadic, `51 01 51 02 01 00 51 03`
represents `[1,2]` followed by `[3]`; `01 00` is TL(0). Without that TL, all three
values are one run. Empty sequences have no wire representation. A COLLECTION's
ordinary singleton-duplicate policy does not apply to declared sequence members.

## Schema and device-information TLV

All communicating parties need compatible schemas. Compatibility is determined by the
contextual item numbers and types. Their generated flat-tree indexes may differ.

The device-information collection starts with a `TC` whose tag is 0 (`0x03`) and ends
with `TE` (`0x00`).
The canonical schema is
[`bin_c/test/device_info.schema`](bin_c/test/device_info.schema). It is referenced instead
of duplicated here so that this document and generated codecs do not drift apart.

The root `info` collection contains the basic device fields, optional slice requests for
large UTF8/BLOB values, a variadic list of binary schema rows, plug-and-play search, UART
configuration and the bootloader request. 

## License

Copyright (C) 2020 by Tauria Ltd tauria@tauria.ee

Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED “AS IS” AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
