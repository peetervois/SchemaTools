# Tschema lean TLV codec for PHP

The PHP codec reads and writes the lean TLV format described in
[`../README.md`](../README.md). Lean messages do not contain stuffing records. Do not
erase, resize or overwrite request elements in place; read the request and construct a
separate response message.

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

The intended mapping is:

| Schema item | PHP representation |
|-------------|--------------------|
| `COLLECTION` | associative array keyed by schema names |
| `VARIADIC` | numerically indexed array, preserving wire order and repeats |
| nested collection/variadic | recursively nested associative or indexed array |
| `FLAG` / TF | boolean `true` when the tag is present |
| `BOOL` | PHP boolean |
| `UINT8`–`UINT64`, `SINT8`–`SINT64` | PHP integer, clamped to the schema width and platform range |
| `FLOAT32`, `FLOAT64` | PHP floating-point value |
| `UTF8` | PHP string decoded from the TLV bytes |
| `BLOB` | PHP binary string |

For a variadic containing different item types, each element remains an ordered item:
flags can be represented by their schema name, while valued items use a one-entry
associative array, for example:

```php
[
    'width',
    ['height' => 102],
    ['label' => 'ready']
]
```

A collection therefore has the object-like form `['width' => true, 'height' => 102]`,
whereas the equivalent variadic is an ordered list. Missing collection members are
omitted. Repeated items in a `VARIADIC` are retained; duplicate members in a
`COLLECTION` follow the codec's selected duplicate policy and should not be relied on
for application semantics. Values that cannot be represented safely by PHP's native
integer or floating-point types must cause conversion failure rather than silent loss.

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
