<?php

require_once __DIR__ . '/../src/Iterator.php';
require_once __DIR__ . '/test_helpers.php';

$size = 64;
$iter = new \Tauria\Schematools\Iterator($size);
test\step(!$iter->next(), 'an empty buffer starts at TE');
test\step($iter->is_end(), 'the empty buffer must point at TE');

test\step($iter->write(1, 300, 'UINT') === 2, 'UINT is encoded as a compact VLUINT');
test\step(substr($iter->message(), 0, 3) === "\x05\xac\x02", 'UINT wire form');
test\step($iter->write(2, 'abc', 'UTF8') === 3, 'UTF8 is encoded as TLV');

$message = $iter->message();
$read = new \Tauria\Schematools\Iterator($message);
$value = 0;
test\step($read->go_to_tag(1), 'UINT tag can be found');
test\step($read->read($value, 'UINT') === 2, 'UINT can be decoded');
test\step($value === 300, 'decoded UINT value');
test\step($read->go_to_tag(2), 'UTF8 tag can be found');
$text = '';
test\step($read->read($text, 'UTF8') === 3, 'UTF8 can be decoded');
test\step($text === 'abc', 'decoded UTF8 value');

test\step($iter->write(1, 7, 'UINT') === 1, 'writing continues by appending after the current item');
test\summary();

?>
