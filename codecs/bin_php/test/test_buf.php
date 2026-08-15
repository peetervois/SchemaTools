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

echo "\n ## Nested collections and malformed input\n";
$nestedSize = 64;
$nested = new \Tauria\Schematools\Iterator($nestedSize);
$nested->next();
test\step($nested->write(1, NULL, 'NULL') > 0, 'TF append');
test\step($nested->write(2, 300, 'UINT') === 2, 'UINT TV append');
test\step($nested->write(3, -65, 'SINT') === 2, 'SINT TV append');
test\step($nested->write(4, 'abc', 'UTF8') === 3, 'TLV append');
test\step($nested->write_scope(5), 'TC append');
test\step($nested->write(1, 7, 'UINT') === 1, 'nested TV append');
test\step($nested->write_scope(6), 'nested TC append');
test\step($nested->write(1, 9, 'UINT') === 1, 'grandchild TV append');
test\step($nested->write_end(), 'grandchild TE append');
test\step($nested->write_end(), 'child TE append');

$decodedMessage = $nested->message();
$decoded = new \Tauria\Schematools\Iterator($decodedMessage);
test\step($decoded->go_to_tag(1) && $decoded->is_null(), 'TF decoding');
$flagSize = 8;
$flag = new \Tauria\Schematools\Iterator($flagSize);
$flag->next();
test\step($flag->write_bool(7, NULL), 'BOOL TF append');
$flagMessage = $flag->message();
$flagRead = new \Tauria\Schematools\Iterator($flagMessage);
$flagValue = false;
test\step($flagRead->go_to_tag(7) && $flagRead->read_bool($flagValue) && $flagValue, 'BOOL TF decoding');
test\step($decoded->go_to_tag(2), 'UINT TV decoding');
$decodedValue = 0;
test\step($decoded->read($decodedValue, 'UINT') === 2 && $decodedValue === 300, 'UINT value decoding');
test\step($decoded->go_to_tag(3), 'SINT TV decoding');
$decodedValue = 0;
test\step($decoded->read($decodedValue, 'SINT') === 2 && $decodedValue === -65, 'SINT value decoding');
test\step($decoded->go_to_tag(4), 'TLV decoding');
$decodedText = '';
test\step($decoded->read($decodedText, 'UTF8') === 3 && $decodedText === 'abc', 'TLV value decoding');
test\step($decoded->go_to_tag(5) && $decoded->is_scope(), 'TC decoding');
test\step($decoded->enter_scope() && $decoded->go_to_tag(1), 'child scope decoding');
$decodedValue = 0;
test\step($decoded->read($decodedValue, 'UINT') === 1 && $decodedValue === 7, 'child value decoding');

$smallMessage = "\0\xa5\x5a";
$small = new \Tauria\Schematools\Iterator($smallMessage);
$small->next();
$smallBefore = $smallMessage;
test\step($small->write(1, 300, 'UINT') === 0, 'oversized append fails');
test\step($smallMessage === $smallBefore, 'failed append preserves the buffer');

$malformedTvMessage = "\x05\x80";
$malformedTv = new \Tauria\Schematools\Iterator($malformedTvMessage);
test\step(!$malformedTv->next() && !$malformedTv->is_ok(), 'unterminated TV invalidates iterator');
$malformedTlvMessage = "\x06\x03\xaa";
$malformedTlv = new \Tauria\Schematools\Iterator($malformedTlvMessage);
test\step(!$malformedTlv->next() && !$malformedTlv->is_ok(), 'truncated TLV invalidates iterator');

$wideSize = 32;
$wide = new \Tauria\Schematools\Iterator($wideSize);
$wide->next();
test\step($wide->write(1, PHP_INT_MAX, 'UINT') > 0, 'maximum PHP UINT append');
test\step($wide->write(2, PHP_INT_MIN, 'SINT') > 0, 'minimum PHP SINT append');
$wideMessage = $wide->message();
$wideRead = new \Tauria\Schematools\Iterator($wideMessage);
$wideValue = 0;
test\step($wideRead->go_to_tag(1) && $wideRead->read($wideValue, 'UINT') > 0 && $wideValue === PHP_INT_MAX, 'maximum PHP UINT round trip');
test\step($wideRead->go_to_tag(2) && $wideRead->read($wideValue, 'SINT') > 0 && $wideValue === PHP_INT_MIN, 'minimum PHP SINT round trip');

$boundedMessage = "\x05\x2a";
$bounded = new \Tauria\Schematools\Iterator($boundedMessage);
$boundedValue = 0;
test\step($bounded->next() && $bounded->read($boundedValue, 'UINT') === 1 && $boundedValue === 42, 'bounded root TV decoding');
test\step(!$bounded->next() && !$bounded->is_ok(), 'root boundary without TE invalidates iterator');

$truncatedCollectionMessage = "\x07\x05\x01";
$truncatedCollection = new \Tauria\Schematools\Iterator($truncatedCollectionMessage);
test\step($truncatedCollection->next() && $truncatedCollection->is_scope(), 'TC header decoding');
test\step(!$truncatedCollection->next() && !$truncatedCollection->is_ok(), 'TC without TE invalidates iterator');

test\summary();

?>
