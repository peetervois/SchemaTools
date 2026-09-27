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

$emptyBlobWire = test\blob_from_hex('0600 092a 00');
$emptyBlobRead = new \Tauria\Schematools\Iterator($emptyBlobWire);
$emptyBlobValue = 'unchanged';
test\step($emptyBlobRead->next() && $emptyBlobRead->is_complete() && !$emptyBlobRead->is_null() && $emptyBlobRead->vlen() === 0, 'zero-length BLOB is a complete TLV item');
test\step($emptyBlobRead->read($emptyBlobValue, 'BLOB') > 0 && $emptyBlobValue === '', 'zero-length BLOB reads as empty string');
$afterEmptyBlob = -1;
test\step($emptyBlobRead->next() && $emptyBlobRead->tag() === 2 && $emptyBlobRead->read($afterEmptyBlob, 'UINT') === 1 && $afterEmptyBlob === 42, 'iteration continues after zero-length BLOB');
$emptyBlobOutputSize = 16;
$emptyBlobOutput = new \Tauria\Schematools\Iterator($emptyBlobOutputSize);
test\step(!$emptyBlobOutput->next() && $emptyBlobOutput->write(1, '', 'BLOB') > 0 && $emptyBlobOutput->write(2, 42, 'UINT') === 1, 'empty BLOB and following item append');
test\step(substr($emptyBlobOutput->message(), 0, 5) === $emptyBlobWire, 'empty BLOB writes TLV length zero, not TF');
$emptyBlobScopeSize = 16;
$emptyBlobScope = new \Tauria\Schematools\Iterator($emptyBlobScopeSize);
test\step(!$emptyBlobScope->next() && $emptyBlobScope->write_scope(1) && $emptyBlobScope->write(2, '', 'BLOB') > 0 && $emptyBlobScope->write_end(), 'scope closes after empty BLOB');
test\step(substr($emptyBlobScope->message(), 0, 5) === test\blob_from_hex('07 0a00 00 00'), 'empty BLOB keeps its nested scope boundary');
$tooSmallBlobWire = "\x00\x00";
$tooSmallBlob = new \Tauria\Schematools\Iterator($tooSmallBlobWire);
test\step(!$tooSmallBlob->next() && $tooSmallBlob->write(1, '', 'BLOB') === 0 && $tooSmallBlobWire === "\x00\x00", 'empty BLOB append rolls back when it cannot fit');
$tagOnlyWire = test\blob_from_hex('04 00');
$tagOnlyRead = new \Tauria\Schematools\Iterator($tagOnlyWire);
$tagOnlyValue = 'unchanged';
test\step($tagOnlyRead->next() && $tagOnlyRead->read($tagOnlyValue, 'BLOB') === 0 && $tagOnlyValue === 'unchanged', 'tag-only item is not an empty BLOB');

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
$sintStart = $wide->idx();
$wideMessage = $wide->message();
$sintMinWire = test\blob_from_hex('09 8080808080808080807f 00');
test\step(substr($wideMessage, $sintStart, strlen($sintMinWire)) === $sintMinWire, 'minimum PHP SINT keeps all sign bits in the tenth VLSINT byte');
$sintMinRead = new \Tauria\Schematools\Iterator($sintMinWire);
$sintMinValue = 0;
test\step($sintMinRead->go_to_tag(2) && $sintMinRead->read($sintMinValue, 'SINT') === 10 && $sintMinValue === PHP_INT_MIN, 'fixed ten-byte PHP SINT minimum decodes exactly');
foreach (array(
    array('SINT16', -32768, '09 80807e 00', 3),
    array('SINT32', -2147483648, '09 8080808078 00', 5),
) as [$format, $minimum, $hex, $valueLength]) {
    $wire = test\blob_from_hex($hex);
    $size = 16;
    $output = new \Tauria\Schematools\Iterator($size);
    test\step(!$output->next() && $output->write(2, $minimum, $format) === $valueLength && substr($output->message(), 0, strlen($wire)) === $wire, $format . ' minimum wire encoding');
    $input = new \Tauria\Schematools\Iterator($wire);
    $decodedMinimum = 0;
    test\step($input->go_to_tag(2) && $input->read($decodedMinimum, $format) === $valueLength && $decodedMinimum === $minimum, $format . ' fixed wire decoding');
}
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

$tlMessage = "\x01\x02\x05\x2a\x08\x00";
$tl = new \Tauria\Schematools\Iterator($tlMessage);
$tlLength = -1;
test\step($tl->next() && $tl->is_tl() && $tl->read_tl($tlLength) && $tlLength === 2, 'TL recognition and length read');
test\step($tl->validate_tl(), 'valid TL item boundary');
$tlSkip = $tl->clone();
test\step($tlSkip->skip_tl() && $tlSkip->next() && $tlSkip->tag() === 2, 'trusted TL skip');
$invalidTlMessage = "\x01\x01\x07\x05\x2a\x00\x08\x00";
$invalidTl = new \Tauria\Schematools\Iterator($invalidTlMessage);
test\step($invalidTl->next() && !$invalidTl->validate_tl(), 'TL destination inside TC is rejected');

$tlScopeMessage = test\blob_from_hex('07 0102 052a 00 08 00');
$safeScope = new \Tauria\Schematools\Iterator($tlScopeMessage);
test\step($safeScope->next() && $safeScope->is_scope() && $safeScope->next() && $safeScope->tag() === 2, 'default iterator scans TL-covered collection contents');
$trustedScope = new \Tauria\Schematools\Iterator($tlScopeMessage);
test\step($trustedScope->trust_tl() === $trustedScope && $trustedScope->next() && $trustedScope->is_scope(), 'TL trust is explicitly enabled');
$trustedChild = $trustedScope->clone();
test\step($trustedChild->enter_scope() && $trustedChild->next() && $trustedChild->is_tl() && $trustedChild->validate_tl(), 'trusted child still exposes and validates TL');
test\step($trustedScope->next() && $trustedScope->tag() === 2, 'trusted iterator jumps over TL-covered collection contents');

$malformedTlScopeMessage = test\blob_from_hex('07 0102 0580 00 08 00');
$safeScope = new \Tauria\Schematools\Iterator($malformedTlScopeMessage);
test\step($safeScope->next() && !$safeScope->next() && !$safeScope->is_ok(), 'default iterator rejects malformed TL-covered contents');
$trustedScope = new \Tauria\Schematools\Iterator($malformedTlScopeMessage);
$trustedScope->trust_tl();
$trustedClone = $trustedScope->clone();
test\step($trustedClone->next() && $trustedClone->next() && $trustedClone->tag() === 2, 'cloned iterator retains TL trust');
$trustedScope->reset();
test\step($trustedScope->next() && $trustedScope->next() && $trustedScope->tag() === 2, 'reset iterator retains TL trust');

$invalidOuterTlMessage = test\blob_from_hex('0106 07 0102 0580 00 08 00');
$invalidOuterTl = new \Tauria\Schematools\Iterator($invalidOuterTlMessage);
test\step($invalidOuterTl->trust_tl()->next() && !$invalidOuterTl->validate_tl(), 'TL validation ignores the trust setting');
$oversizedTlScopeMessage = test\blob_from_hex('07 017f 00 08 00');
$oversizedTlScope = new \Tauria\Schematools\Iterator($oversizedTlScopeMessage);
test\step($oversizedTlScope->trust_tl()->next() && !$oversizedTlScope->next() && !$oversizedTlScope->is_ok(), 'trusted TL jump rejects out-of-buffer length');
$overflowTlMessage = "\x01" . str_repeat("\x80", 9) . "\x01\x00";
$overflowTl = new \Tauria\Schematools\Iterator($overflowTlMessage);
$overflowLength = 17;
test\step($overflowTl->next() && !$overflowTl->read_tl($overflowLength) && $overflowLength === 17 && !$overflowTl->skip_tl(), 'TL length above PHP_INT_MAX cannot move the iterator backwards');
$emptyTlScopeMessage = test\blob_from_hex('07 0100 00 08 00');
$emptyTlScope = new \Tauria\Schematools\Iterator($emptyTlScopeMessage);
test\step($emptyTlScope->trust_tl()->next() && $emptyTlScope->next() && $emptyTlScope->tag() === 2, 'trusted zero-length TL remains finite');

$tlSize = 16;
$tlOutput = new \Tauria\Schematools\Iterator($tlSize);
test\step(!$tlOutput->next() && $tlOutput->write_tl(2), 'canonical TL write');
test\step(substr($tlOutput->message(), 0, 3) === "\x01\x02\x00", 'canonical TL wire bytes');
$reservedTl = \Tauria\Schematools\Iterator::encode_tl(0, 3);
test\step($reservedTl === "\x01\x80\x80\x00", 'fixed-width TL reservation');
test\step(\Tauria\Schematools\Iterator::patch_tl($reservedTl, 1, 3, 300) && $reservedTl === "\x01\xac\x82\x00", 'fixed-width TL patch');

test\summary();

?>
