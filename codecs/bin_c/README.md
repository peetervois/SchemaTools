# Tschema lean TLV codec for C

The C codec reads and writes the lean TLV format described in
[`../README.md`](../README.md). The format does not support resizing or erasing fields
in place. Handle a request with separate input and output buffers: iterate over the
input, validate values against the schema, and append the selected response values to
the output.

## Interfaces

The codec has two layers:

- `src/tschema_codec.h` provides raw TLV iteration and writing. Use it when the
  application already knows every tag and type.
- `src/tschema_check.h` combines the TLV iterator with a generated flat-tree schema. Use
  it when incoming tags and types must be checked against a schema.

Neither layer changes the wire-format rules. `FLAG` uses TF; `BOOL`, `UINT8`–`UINT64`
and `SINT8`–`SINT64` use TV; byte strings use TLV; and collections use TC followed by TE.

## Generate and load a schema

Generate the device-information C data from the repository root:

```sh
./schemacheck.py --C=full codecs/bin_c/test/device_info.schema \
    --out-path=codecs/bin_c/test/
```

The generated header declares a `tsch_blob_t` containing the encoded flat tree and emits
hierarchical names for schema rows. Initialise the schema with the blob fields:

```c
#include "tschema_check.h"
#include "tschema_device_info_schema.h"

tsch_schema_t schema;

bool ok = tsch_schema_init(
    &schema,
    tschema_device_info_flatrows
);
```

Generated names include the full schema path. For example, use
`TSCH_NAM_DEVICE_INFO__info` and `TSCH_NAM_DEVICE_INFO__info_msglen`, not the obsolete
flat forms `TSCH_NAM_DEVICE_INFO_info` and `TSCH_NAM_DEVICE_INFO_msglen`.

## Low-level iterator

Use the low-level iterator when the application already knows the numeric tags and their
forms. It decodes or appends one scope at a time without loading a schema. Use the
caller-provided buffer lengths; `sizeof(buf)` is only the pointer size when `buf` is a
function parameter.

```c
bool handle(tsch_blob_t request, tsch_blob_t response)
{
    tsch_iter_t input;
    tsch_iter_t output;

    tsch_iter_init_input(&input, request);
    tsch_iter_init_output(&output, response);

    bool rv = true;

    while (rv && tsch_iter_next(&input))
    {
        if (input.tag == 1)
        {
            uint32_t value;
            if (rv) { rv = tsch_iter_read(&input, &value); }
            if (rv) { rv = tsch_iter_write(&output, input.tag, &value); }
        }
        /* Unknown input items are intentionally skipped. */
    }
    if (rv) { rv = tsch_iter_is_end_multiple(&input, &output, NULL); }
    return rv;
}
```

For schema-generated messages, every nonzero tag is unique within its scope; the schema
therefore determines the item form and dispatch code does not need a second `lc` check.

Writes are append-only. A write that does not fit leaves the output buffer and iterator
unchanged. Every raw iterator value writer returns `true` on success and `false` on
failure, including empty BLOB and UTF8 values. Keep input and output storage
non-overlapping.

Each iterator represents exactly one scope. When it points at a TC item, initialise a
separate child iterator with `tsch_iter_enter_scope(&child, &parent)`. Scope entry excludes
one trailing byte belonging to the parent. Repeating this for nested scopes reduces the
visible buffer by one byte per enclosing scope without retaining a nesting counter. The
child stops at that collection's TE; the parent remains on the TC and its next step skips
the complete collection. The child's blob begins at the collection contents, and its
indexes begin at zero, so resetting it returns to the beginning of that scope.
`tsch_iter_next()` uses a temporary nesting depth only while skipping nested TC items.

While writing, the current automatic TE is the append position. An appended item replaces
that TE and supplies the next one. Primitive writes leave the iterator on this new TE, so
primitive items can be appended consecutively without calling `tsch_iter_next()`. A TC write
stays on the TC header so a child iterator can be initialized from it. The child iterator
can be written immediately after entering an empty formatted scope; no initial
`tsch_iter_next()` is needed. Reading still starts with `tsch_iter_next()`, so its first item
is not skipped. The child cannot advance past its own TE. After finishing a child,
`tsch_iter_write_end()` supplies the automatic TE at which its parent can continue
appending. Pass the parent as `tsch_iter_write_end(&child, &parent)` to advance it to that
TE; pass `NULL` if no parent iterator was retained. A successfully closed child is
invalidated.

At the root, message framing belongs to the application. A bounded message may end at
`blob.len`; a TE may also be present when the encoding or transport uses one. Nested
collections always end with TE.

## Schema-aware flaterator

The flaterator combines a low-level iterator with a generated schema flat tree. For each
message item it identifies the corresponding schema row, exposes the schema name and type,
and provides typed reads and schema-directed writes. In permissive builds it skips
well-formed items not described by the schema; strict builds stop on unknown items and
duplicate COLLECTION tags. VARIADIC tags may repeat in either mode.

A `tsch_flater_t` represents one schema scope and its matching binary scope. When it
points at a COLLECTION or VARIADIC, initialise a separate child with
`tsch_flater_enter_scope(&child, &parent)`. Resetting the child returns to the beginning
of that child scope, while the parent remains positioned on the scope item. Use a normal
structure copy when only an independent copy of the same scope is needed.
`tsch_flater_write_scope()` uses the same scope entry, so its callback sees capacity
reduced by one byte for every enclosing scope that still needs a TE.

### Reading a schema-described message

`tsch_flater_go_to()` fills a separate result and leaves its initial flaterator unchanged.
The typed read macro checks the destination type at compile time and uses the schema to
perform the supported conversion.

```c
bool read_device_info(
    tsch_schema_t *schema,
    tsch_blob_t message,
    uint32_t *message_length,
    tsch_blob_t *device_name)
{
    tsch_flater_t root;
    tsch_flater_t info_item;
    tsch_flater_t info;
    bool rv = true;

    if (rv) { rv = tsch_flater_init_input(&root, schema, message, NULL); }
    if (rv) {
        rv = tsch_flater_go_to(
                 &info_item,
                 &root,
                 TSCH_NAM_DEVICE_INFO__info)->idx != 0;
    }
    if (rv) { rv = tsch_flater_enter_scope(&info, &info_item); }
    if (rv) {
        rv = tsch_flater_read(
                 &info,
                 message_length,
                 TSCH_NAM_DEVICE_INFO__info_msglen);
    }
    if (rv) {
        rv = tsch_flater_read(
                 &info,
                 device_name,
                 TSCH_NAM_DEVICE_INFO__info_name);
    }

    return rv;
}
```

### Creating a message with scope callbacks

`tsch_flater_init_output()` formats the output buffer. `TSCH_FLATER_WRITE_SCOPE` opens a
schema-described COLLECTION or VARIADIC and supplies its child flaterator as `sfl` to the callback body.
Returning false, failing to close the scope, or running out of space rolls the scope write
back. The scoped syntax uses GNU C nested functions and therefore requires `gnu11`.

```c
bool write_device_info(tsch_schema_t *schema, tsch_blob_t response)
{
    tsch_flater_t root;
    bool rv = true;
    if (rv) { rv = tsch_flater_init_output(&root, schema, response, NULL); }

    if (rv) { rv = TSCH_FLATER_WRITE_SCOPE(
        &root,
        TSCH_NAM_DEVICE_INFO__info)
    {
        uint32_t message_length = 256;
        bool rv = true;
        if (rv) { rv = tsch_flater_write(
                           sfl,
                           TSCH_NAM_DEVICE_INFO__info_msglen,
                           &message_length) != 0; }

        if (rv) { rv = TSCH_FLATER_WRITE_SCOPE(
            sfl,
            TSCH_NAM_DEVICE_INFO__info_schurl)
        {
            uint32_t origin = 0;
            bool rv = true;
            if (rv) { rv = tsch_flater_write(
                               sfl,
                               TSCH_NAM_DEVICE_INFO__info_slice_orig,
                               &origin) != 0; }
            if (rv) { rv = tsch_flater_write(
                               sfl,
                               TSCH_NAM_DEVICE_INFO__info_slice_data,
                               "https://example.com/device.schema") != 0; }
            return rv;
        }
        TSCH_FLATER_CLOSE_SCOPE;

        return rv;
    }
    TSCH_FLATER_CLOSE_SCOPE; }

    return rv;
}
```

The canonical device-information schema is
[`test/device_info.schema`](test/device_info.schema). Its UTF8 fields are direct TLV
values, `serial` is a TV `UINT64`, slices are requested through `info.slice`, and binary
schema rows are carried by the `info.schbin` variadic.

Both `tsch_iter_read()` and `tsch_flater_read()` return `bool`. For a `tsch_blob_t`,
`len` is the available destination capacity before the call and the decoded value
length after a successful call. Empty BLOB values therefore succeed with `len == 0`.
On failure, the original capacity and destination bytes remain unchanged. Restore the
capacity before reusing the same BLOB as the destination of another read.

## Numeric conversions

`tsch_flater_read()` and `tsch_flater_write()` use the schema type together with the C
pointer type selected by `_Generic`. Schemas use explicit `FLOAT32` and `FLOAT64`:
writing always emits the declared four- or eight-byte width. Reading uses the wire width
and converts it to the caller's `float` or `double`, which supports schema evolution.

| Conversion | Rule |
| ---------- | -------------- |
| Unsigned integer narrowing | Clamp to the most restrictive schema/destination maximum. |
| Signed integer narrowing | Clamp to the most restrictive signed range. |
| Unsigned to signed | Clamp values above the signed maximum. |
| Signed to unsigned | Clamp negative values to zero and high values to the unsigned maximum. |
| Integer to `FLOAT32`/`FLOAT64` | Normal IEEE rounding is accepted; finite overflow clamps to the type's limit. |
| `FLOAT32`/`FLOAT64` to integer | The value must be finite and within the destination range; its fractional part is discarded toward zero. |
| float32 to float64 | Every finite float32 value is represented exactly. |
| float64 to float32 | Fractional rounding is accepted when truncation toward zero keeps the same integral value; overflow clamps. |
| `BOOL` to numeric | False becomes zero and true becomes one. |
| Numeric to `BOOL` | Zero is false and every nonzero value is true. |

The integer wire representation has no fixed width. `UINT8`–`UINT64` and
`SINT8`–`SINT64` are schema constraints. A permissive clamped read writes the clamp and
returns true; a strict-policy clamped read writes the same clamp and returns false.
Missing and malformed reads leave the destination unchanged.

`FLOAT32` always writes an IEEE float32 and `FLOAT64` always writes an IEEE float64.
NaN is not written; the failed write leaves the automatic TE and existing bytes intact.
Positive/negative infinity and finite values outside the target float range clamp to the
largest/smallest finite value. A wire NaN produces no C value, while wire infinity is
clamped before conversion.

A present schema `FLAG` reads as true; an explicitly requested absent `FLAG` reads
successfully as false. Writing false omits the item and reports
`TSCH_FLATER_FLAG_FALSE_OMITTED`; policy decides whether omission returns success.

## Validation policy and diagnostics

Both flaterator initializers accept an `error_cb`. `NULL` selects
`tsch_flater_permissive_error_cb`; pass `tsch_flater_strict_error_cb` for the built-in
strict policy. Every confirmed diagnostic sets the sticky root `has_errors` flag.
`tsch_flater_reset()` preserves it and `tsch_flater_reset_errors()` clears it explicitly.
Custom variadic callbacks can delegate through the public `*_error_vcb()` helpers; use
`va_copy` if the application also inspects the arguments. Scoped flaterators retain a
pointer to the initialized root, which must therefore remain at a stable address.

## License

Copyright (C) 2020 by Tauria Ltd tauria@tauria.ee

Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED “AS IS” AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
