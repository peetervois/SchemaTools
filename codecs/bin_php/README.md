# Tschema lean TLV codec for PHP

The PHP codec reads and writes the lean TLV format described in
[`../README.md`](../README.md). Lean messages do not contain stuffing records. Do not
erase, resize or overwrite request elements in place; read the request and construct a
separate response message.

## Contents

- [Loading the codec](#loading-the-codec)
- [Lean message processing](#lean-message-processing)
- [Iterator API](#iterator-api)
- [Schema-aware access](#schema-aware-access)
- [Complete message conversion](#complete-message-conversion)
- [Relationship between TLV and PHP data](#relationship-between-tlv-and-php-data)
	- [FLAG in variadics and collections](#flag-in-variadics-and-collections)
	- [VARIADIC](#variadic)
	- [COLLECTION](#collection)
	- [Simple sequences](#simple-sequences)
- [Tests](#tests)

## Loading the codec

The package uses Composer PSR-4 autoloading. From `codecs/bin_php`, generate the autoloader
and include it from the application:

```sh
composer dump-autoload
```

```php
<?php

require __DIR__ . '/vendor/autoload.php';

use Tauria\Schematools\Iterator;

$request = receive_message();
$input = new Iterator($request);

if (!$input->is_ok()) {
    throw new RuntimeException('Invalid TLV message');
}
```

The namespace is `Tauria\Schematools`; there is no standalone `tschema_codec.php` include.

## Lean message processing

Iterate over the input and decode each value using its schema type. Schemas use
`UINT8`–`UINT64` and `SINT8`–`SINT64`; the width constrains the value while the lean TV
wire representation remains variable-length.

Build the response in different storage and append only the fields that should be
returned. Collections must be opened with TC and closed with TE. A response must never
depend on stuffing, `erase()`, or an in-place overwrite succeeding.

Conceptually, a handler follows this flow:

```php
<?php

use Tauria\Schematools\Iterator;

function handle(string $request): string
{
    $input = new Iterator($request);

    // 1. Iterate over $input and validate tags and types against the schema.
    // 2. Create independent output storage sized for the response.
    // 3. Append accepted values to an output Iterator.
    // 4. Close every collection and return only the bytes that were written.

    if (!$input->is_ok()) {
        throw new RuntimeException('Invalid TLV message');
    }

    return build_response_from($input);
}
```

`Iterator` is the raw TLV interface. `Flaterator` combines an iterator with a generated
flat-tree schema and should be preferred when untrusted messages need schema validation.
Both accept an optional error callback and strict-policy selection. The permissive and
strict defaults are `Iterator::permissive_error_callback` and
`Iterator::strict_error_callback`; callbacks receive a reason string and details array.
Clamped reads publish the clamp even when strict policy makes the operation fail, and
callback exceptions propagate normally.

## Iterator API

An iterator can read an existing binary message or append to a preallocated PHP string
buffer. Reading is normally performed by advancing first and then inspecting the current
item:

```php
$iter = new Iterator($message);
while ($iter->next()) {
    $tag = $iter->tag();
    if ($iter->is_scope()) {
        // Use enter_scope() to iterate the collection contents.
        continue;
    }
    $value = null;
    $iter->read($value, 'UINT');
}
```

The schema-aware formats are `UINT8`–`UINT64`, `SINT8`–`SINT64`, `FLOAT32`, `FLOAT64`,
`BOOL`, `UTF8`, and `BLOB`. Raw `UINT` and `SINT` remain iterator wire-format names,
not schema primitives.
`write_bool($tag, NULL)` writes a tag-only TF flag; a PHP boolean writes a generic
integer value. A collection is opened and closed explicitly:

```php
$output = new Iterator(128);
$output->write_scope(5);
$output->write(1, 42, 'UINT');
$output->write_end();
$message = $output->message();
```

TL (`01 VLUINT(length)`) is a wire control rather than a schema or PHP value. Use
`is_tl()`, `read_tl()` and `validate_tl()` on the raw iterator. Safe schema-aware
iteration validates and consumes TL before schema lookup; `has_sequence_boundary()`
retains the boundary event without returning an application value. `skip_tl()` is only
for trusted navigation because it checks buffer bounds but does not validate the covered
items. `write_tl()` appends the canonical form. `Iterator::encode_tl()` and
`Iterator::patch_tl()` provide exact-width reservation and in-place patching for a binary
string without resizing it. Invalid endpoints report `INVALID_TL_HINT`.

For an already trusted or validated message, call `$iter->trust_tl()` to let `next()`
jump over TL-covered bytes when it skips a collection. A TL inside the collection can
cover its body, making that skip independent of the body's item count. The setting
survives `reset()` and is copied by `clone()`; it does not hide items during ordinary
same-scope iteration. `validate_tl()` always scans safely. Trusted jumps check buffer
bounds but do not validate the skipped bytes or the same-scope endpoint.

For schema-aware traversal, call `$flat->trust_tl()` before cloning child scopes. It
forwards the setting to the embedded iterator; there is no second flag. Skipped nested
items do not generate validation callbacks.

Writes are append-only. The iterator does not resize, stuff, or overwrite an existing
item. If an item does not fit, the write returns failure and the iterator preserves its
previous append position and buffer contents. The buffer must leave room for the
automatic zero-byte TE marker.

`is_end()` identifies the zero-byte TE marker in a scope. The application decides when
the root message has ended; `is_ok()` must be checked after malformed or truncated input.
Use `enter_scope()` and `exit_scope()` for nested collections, and `go_to_tag()` to scan
for a tag in the current scope.

## Schema-aware access

`Flaterator` receives a generated flat-tree schema array and optionally a binary message.
It accepts a tag number, schema name, or dotted/array path in `go_to()`:

```php
$flat = new Flaterator($schema, $message);
$name = $flat->go_to('info.name')->read();
$data = $flat->go_to('info.slice.data')->read();
```

`clone()` creates an independent flaterator, which is useful when reading several fields
without moving the caller's position. `go_eof()` advances to the end of the current
message. Schema rows describe the structure and PHP values are returned using normal
PHP types (integers, floats, strings, arrays, and objects); the schema is not limited to
the binary TLV representation.

## Complete message conversion

The standalone `src/decoder.php` and `src/encoder.php` helpers convert a complete message using
the generated schema and cloned flaterators. They recursively visit nested scopes while
keeping the raw TLV iterator internal:

```php
require_once __DIR__ . '/src/decoder.php';
require_once __DIR__ . '/src/encoder.php';

$data = decode_message($schema, $message);
$message = encode_message($schema, $data, 4096);
```

`decode_message()` returns the anonymous root variadic as an ordered PHP list. The
`$capacity` argument of `encode_message()` is the preallocated output size; encoding
fails if the message does not fit. The encoder returns the message through its root TE,
without unused capacity bytes.

## Relationship between TLV and PHP data

The binary message carries numeric tags and values, while PHP data carries schema names
and native values. The generated flat-tree schema provides the relationship between
them. PHP data does not contain the TLV form, tag number, value length or `TE`; the codec
obtains or produces those from the schema and the PHP container in which an item appears.

The primitive representations are:

| Schema type | TLV form | PHP representation |
| --- | --- | --- |
| `FLAG` | TF: tag only | A name string in a `VARIADIC`, or an associative-array entry with value `true` in a `COLLECTION` |
| `BOOL` | TV | PHP boolean `false` or `true`; the encoder writes 0 or 1 and the decoder treats any non-zero value as true |
| `UINT8`–`UINT64` | TV with unsigned VLUINT | PHP integer greater than or equal to zero |
| `SINT8`–`SINT64` | TV with signed VLUINT | PHP integer |
| `FLOAT32`, `FLOAT64` | TLV containing four or eight little-endian bytes | PHP floating-point value |
| `UTF8` | TLV containing UTF-8 bytes | PHP string |
| `BLOB` | TLV containing arbitrary bytes | PHP binary string |

An empty BLOB is a present zero-length TLV value and decodes to `''`; it is not a
missing field or a tag-only FLAG.

The schema width sets the numeric clamping range. Integer values are also limited by
the platform's `PHP_INT_MIN` and `PHP_INT_MAX`. A fractional PHP number supplied for an
integer schema type is converted to an integer by truncation toward zero.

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

The corresponding PHP value is a numerically indexed root array containing a one-entry
associative array:

```php
$data = [
    ['sample' => [
        'enabled' => true,
        'ready' => true,
        'count' => 300,
        'delta' => -2,
        'title' => 'Hi',
        'payload' => "\x00\x10\xff",
    ]],
];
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

```php
['active', 'active', 'active']
```

In a `COLLECTION`, the same wire item becomes an associative-array entry:

```php
['enabled' => true]
```

An absent FLAG produces neither a list entry nor an associative-array entry; it does
not decode as `false`. When encoding, an entry such as `['enabled' => false]` invokes
`FLAG_FALSE_OMITTED`. Permissive policy omits the TF item and continues. Strict policy
vetoes it and `encode_message()` throws `RuntimeException`.

### VARIADIC

A `VARIADIC` becomes a numerically indexed array. Each FLAG is represented directly by
its name. Every other primitive or scoped item is represented by an associative array
with exactly one entry. Items may repeat, and their order is preserved.

For this schema:

```text
events : VARIADIC = 2
    active : FLAG = 1
    ok : BOOL = 2
    value : SINT16 = 3
:END
```

the PHP and binary representations are:

```php
$data = [
    ['events' => [
        'active',
        ['ok' => false],
        ['value' => -2],
        'active',
    ]],
];
```

```text
0b 04 0900 0d7e 04 00 00
```

`0b` opens `events`; the two `04` items are repeated flags. `0900` contains boolean
false and `0d7e` contains signed -2. The final two `00` items close `events` and the
root message.

### COLLECTION

A `COLLECTION` becomes one associative array keyed by schema names. Its scoped children
become nested associative or numerically indexed arrays. Members are optional, and
associative-array iteration order has no schema meaning. For example:

```php
$data = [
    ['sample' => [
        'ready' => false,
        'payload' => "\x12\x34\x56",
    ]],
];
```

encodes as:

```text
07 0900 1a03123456 00 00
```

The missing `enabled`, `count`, `delta` and `title` entries produce no binary items.
Unlike a `VARIADIC`, an associative array cannot preserve duplicate keys. Duplicate
members found while decoding a binary `COLLECTION` follow the selected codec policy and
should not be relied on for application semantics.

### Simple sequences

For `[a_sequence] : UINT8 = 20`, generated PHP schema rows carry
`'sequence' => true` while `'type'` stays `'UINT8'`. `decode_message()` collects
all occurrences within a COLLECTION under one associative-array key, for example
`array('a_sequence' => array(1, 2))`, including when other members intervene.
Inside a VARIADIC, each uninterrupted run is one one-entry array:
`array(array('a_sequence' => array(1, 2)), array('a_bool' => false),
array('a_sequence' => array(3)))`. `encode_message()` inserts TL(0), `01 00`,
between adjacent same-name runs; a decoder treats it as a delimiter regardless
of whether its length is trusted for skipping. TL inside a nested item does not
split the parent run. A FLAG sequence contains `true` elements, and a complex
sequence contains one nested PHP array per occurrence. Empty sequences emit no
wire items and are indistinguishable from absent members after decoding.

## Tests

Run the PHP checks from the repository root:

```sh
php codecs/bin_php/test/test_buf.php
php codecs/bin_php/test/test_flater.php
php codecs/bin_php/test/test_codec_conversion.php
php -l codecs/bin_php/src/Iterator.php
php -l codecs/bin_php/src/Flaterator.php
```

The buffer tests cover TF/TV/TLV/TC/TE items, nested scopes, malformed input, rollback,
and PHP integer limits. The flaterator tests cover schema-path navigation, nested reads,
cloning, and end-of-message handling.
