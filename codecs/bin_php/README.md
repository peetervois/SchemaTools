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

Iterate over the input and decode each value using its schema type. Use `UINT` and `SINT`
for the variable-length integer forms; fixed-width names such as `UINT-32` and `SINT-32`
are not part of the lean wire format.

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
