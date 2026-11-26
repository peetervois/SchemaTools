<?php

require_once __DIR__ . '/../src/encoder.php';
require_once __DIR__ . '/../src/decoder.php';
require_once __DIR__ . '/tschema_allitems_schema.php';
require_once __DIR__ . '/test_helpers.php';

$schema = tschema_flattree\allitems::$schema;
$message = array(
    'test_flag', array('test_bool' => false), array('test_uint' => 34567), array('test_sint' => -34567),
    array('test_float32' => 12.345), array('test_float64' => 12.345678901234567), array('test_utf8' => 'abcdöäõüøå'),
    array('test_blob' => test\blob_from_hex('123456789012345678901234567890')),
    array('test_uint16' => 65535), array('test_uint32' => 4294967295), array('test_uint8' => 255),
    array('test_sint16' => -32768), array('test_sint32' => -2147483648), array('test_sint8' => -128), 'test_flag',
);
$message_hex = 'a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 c11fffff03 c51fffffffff0f c91fff01 cd1f80807e d11f8080808078 d51f807f a01f 00';
$encoded = encode_message($schema, $message);
test\step($encoded === test\blob_from_hex($message_hex), 'allitems encoded hex matches reference');
$decoded = decode_message($schema, $encoded);
var_export($decoded);
echo "\n";
test\step($decoded[0] === 'test_flag' && $decoded[1]['test_bool'] === false && $decoded[2]['test_uint'] === 34567 && $decoded[3]['test_sint'] === -34567, 'scalar values decode');
test\step(abs($decoded[4]['test_float32'] - 12.345) <= 0.0005, 'FLOAT32 decoding tolerance');
test\step(array_slice($decoded, 5) === array_slice($message, 5), 'remaining allitems values decode');

foreach (array(
    array('test_sint16', -32768, 'cd1f80807e 00'),
    array('test_sint32', -2147483648, 'd11f8080808078 00'),
) as [$name, $minimum, $hex]) {
    $minimumMessage = array(array($name => $minimum));
    $minimumWire = test\blob_from_hex($hex);
    test\step(encode_message($schema, $minimumMessage) === $minimumWire, $name . ' minimum schema encoding');
    test\step(decode_message($schema, $minimumWire, true) === $minimumMessage, $name . ' minimum schema decoding');
}
$sint_min_message = array(array('test_sint' => PHP_INT_MIN));
$sint_min_binary = test\blob_from_hex('ad1f8080808080808080807f 00');
test\step(encode_message($schema, $sint_min_message) === $sint_min_binary, 'SINT64 minimum uses ten VLSINT bytes with sign extension');
test\step(decode_message($schema, $sint_min_binary, true) === $sint_min_message, 'SINT64 minimum decodes through the schema');

// The same literal SINT64 payloads are tested in C, Python 3, and JavaScript.
// On 64-bit PHP, values outside JavaScript's safe range remain exact integers.
$sint64_cases = array(
    array(-281474976710655, '81808080808040'),
    array(-281474976710656, '80808080808040'),
    array(-281474976710657, 'ffffffffffffbf7f'),
    array(-9007199254740990, '8280808080808070'),
    array(-9007199254740991, '8180808080808070'),
    array(0, '00'),
    array(281474976710655, 'ffffffffffff3f'),
    array(281474976710656, '808080808080c000'),
    array(281474976710657, '818080808080c000'),
    array(9007199254740990, 'feffffffffffff0f'),
    array(9007199254740991, 'ffffffffffffff0f'),
    array(-9007199254740992, '8080808080808070'),
    array(-9007199254740993, 'ffffffffffffff6f'),
    array(9007199254740992, '8080808080808010'),
    array(9007199254740993, '8180808080808010'),
    array(PHP_INT_MIN, '8080808080808080807f'),
    array(PHP_INT_MAX, 'ffffffffffffffffff00'),
);
foreach ($sint64_cases as [$value, $payload_hex]) {
    $native = array(array('test_sint' => $value));
    $wire = test\blob_from_hex('ad1f' . $payload_hex . '00');
    test\step(encode_message($schema, $native) === $wire, $value . ' SINT64 encoding');
    test\step(decode_message($schema, $wire, true) === $native, $value . ' SINT64 decoding');
}

// Sample both signs at each of the ten possible SINT64 payload lengths.
for ($payload_len = 1; $payload_len <= 10; $payload_len++) {
    $high_bit = 1 << ($payload_len === 10 ? 62 : 7 * $payload_len - 2);
    foreach ([-1, 1] as $sign) {
        $magnitude = random_int($high_bit, $high_bit | ($high_bit - 1));
        $value = $sign < 0 ? -$magnitude - 1 : $magnitude;
        $native = array(array('test_sint' => $value));
        $wire = encode_message($schema, $native, 4096, true);
        test\step(strlen($wire) === $payload_len + 3, $value . ' random SINT64 encoded length');
        test\step(decode_message($schema, $wire, true) === $native, $value . ' random SINT64 round trip');
    }
}

$variadic = array(array('test_variadic' => array('a_flag', 'a_flag', 'a_flag')));
$variadic_hex = 'c302 a01f a01f a01f 00 00';
$variadic_encoded = encode_message($schema, $variadic);
$variadic_binary = test\blob_from_hex($variadic_hex);
test\step($variadic_encoded === $variadic_binary, 'variadic encoded hex matches reference');
test\step(decode_message($schema, $variadic_binary) === $variadic, 'variadic decodes');

$collection = array(array('test_collection' => array('a_flag' => true, 'a_bool' => false, 'a_sint' => -456)));
$collection_hex = '2b a01f a51f00 ad1fb87c 00 00';
$collection_encoded = encode_message($schema, $collection);
$collection_binary = test\blob_from_hex($collection_hex);
test\step($collection_encoded === $collection_binary, 'collection encoded hex matches reference');
test\step(decode_message($schema, $collection_binary) === $collection, 'collection decodes');

$root_sequence = array(array('test_root_sequence' => array(1, 2)));
$root_sequence_binary = test\blob_from_hex('d91f01 d91f02 00');
test\step(encode_message($schema, $root_sequence) === $root_sequence_binary, 'root sequence encoding');
test\step(decode_message($schema, $root_sequence_binary, true) === $root_sequence, 'root sequence decoding');
test\step(encode_message($schema, array(array('test_root_sequence' => array()))) === "\0", 'empty sequence emits no item');
$empty_sequence_binary = "\0";
test\step(decode_message($schema, $empty_sequence_binary) === array(), 'empty sequence decodes as absence');

$sequence_collection_hex = '2b 5101 a51f00 5102 54 54 00 00';
$sequence_collection = array(array('test_collection' => array('a_sequence' => array(1, 2), 'a_bool' => false, 'a_flags' => array(true, true))));
$sequence_collection_binary = test\blob_from_hex($sequence_collection_hex);
test\step(decode_message($schema, $sequence_collection_binary, true) === $sequence_collection, 'strict collection accumulates interleaved sequence members');
test\step(encode_message($schema, $sequence_collection) === test\blob_from_hex('2b 5101 5102 a51f00 54 54 00 00'), 'collection sequence encoding');
$collection_tl = test\blob_from_hex('2b 5101 0100 5102 00 00');
test\step(decode_message($schema, $collection_tl, true) === array(array('test_collection' => array('a_sequence' => array(1, 2)))), 'TL does not split a collection sequence');

$sequence_variadic = array(array('test_variadic' => array(array('a_sequence' => array(1, 2)), array('a_bool' => false), array('a_sequence' => array(3)))));
$sequence_variadic_hex = 'c302 5101 5102 a51f00 5103 00 00';
$sequence_variadic_binary = test\blob_from_hex($sequence_variadic_hex);
test\step(encode_message($schema, $sequence_variadic) === $sequence_variadic_binary, 'variadic separated runs encode');
test\step(decode_message($schema, $sequence_variadic_binary, true) === $sequence_variadic, 'variadic separated runs decode');
$adjacent_runs = array(array('test_variadic' => array(array('a_sequence' => array(1, 2)), array('a_sequence' => array(3)))));
$adjacent_runs_binary = test\blob_from_hex('c302 5101 5102 0100 5103 00 00');
test\step(encode_message($schema, $adjacent_runs) === $adjacent_runs_binary, 'adjacent runs encode with TL separator');
test\step(decode_message($schema, $adjacent_runs_binary, true) === $adjacent_runs, 'adjacent runs decode across TL separator');
$unknown_delimiter = test\blob_from_hex('c302 5101 6500 5102 00 00');
test\step(decode_message($schema, $unknown_delimiter, true) === array(array('test_variadic' => array(array('a_sequence' => array(1)), array('a_sequence' => array(2))))), 'unknown item separates variadic runs');

$complex_sequence = array(array('test_collection_sequence' => array(array('a_sequence' => array(1)), array('a_sequence' => array(2)))));
$complex_sequence_binary = test\blob_from_hex('df1f 5101 00 df1f 5102 00 00');
test\step(encode_message($schema, $complex_sequence) === $complex_sequence_binary, 'complex sequence encoding');
test\step(decode_message($schema, $complex_sequence_binary, true) === $complex_sequence, 'complex sequence decoding');
$nested_tl = test\blob_from_hex('df1f 5101 0100 5102 00 df1f 5103 00 00');
test\step(decode_message($schema, $nested_tl, true) === array(array('test_collection_sequence' => array(array('a_sequence' => array(1, 2)), array('a_sequence' => array(3))))), 'nested TL does not split enclosing sequence');

// Direct [name] declarations for all primitive and complex base types.
$sequence_type_cases = array(
    array('seq_flag', array(true, true), '50 50 00'),
    array('seq_bool', array(false, true), '5500 5501 00'),
    array('seq_uint8', array(1, 2), '5901 5902 00'),
    array('seq_uint16', array(1, 2), '5d01 5d02 00'),
    array('seq_uint32', array(1, 2), '6101 6102 00'),
    array('seq_uint64', array(1, 2), '6501 6502 00'),
    array('seq_sint8', array(-1, 1), '697f 6901 00'),
    array('seq_sint16', array(-1, 1), '6d7f 6d01 00'),
    array('seq_sint32', array(-1, 1), '717f 7101 00'),
    array('seq_sint64', array(-1, 1), '757f 7501 00'),
    array('seq_float32', array(1.5, -2.0), '7a040000c03f 7a04000000c0 00'),
    array('seq_float64', array(1.5, -2.0), '7e08000000000000f83f 7e0800000000000000c0 00'),
    array('seq_utf8', array('A', 'é'), '82010141 820102c3a9 00'),
    array('seq_blob', array(test\blob_from_hex('00ff'), test\blob_from_hex('01')), '86010200ff 86010101 00'),
    array('seq_collection', array(array('value' => 1), array('value' => 2)), '8b01 0501 00 8b01 0502 00 00'),
    array('seq_variadic', array(array(array('value' => 1)), array(array('value' => 2))), '8f01 0501 00 8f01 0502 00 00'),
);
foreach ($sequence_type_cases as [$name, $values, $expected_hex]) {
    $native = array(array($name => $values));
    $binary = test\blob_from_hex($expected_hex);
    test\step(encode_message($schema, $native) === $binary, $name . ' sequence encoding');
    test\step(decode_message($schema, $binary, true) === $native, $name . ' sequence decoding');
}
$complex_run_cases = array(
    array('seq_collection', array('value' => 1), array('value' => 2), '8b01 0501 00 0100 8b01 0502 00 00'),
    array('seq_variadic', array(array('value' => 1)), array(array('value' => 2)), '8f01 0501 00 0100 8f01 0502 00 00'),
);
foreach ($complex_run_cases as [$name, $first, $second, $expected_hex]) {
    $native = array(array($name => array($first)), array($name => array($second)));
    $binary = test\blob_from_hex($expected_hex);
    test\step(encode_message($schema, $native) === $binary, $name . ' TL-separated encoding');
    test\step(decode_message($schema, $binary, true) === $native, $name . ' TL-separated decoding');
}

$empty_blob = array(array('test_blob' => ''));
$empty_blob_binary = test\blob_from_hex('ba1f00 00');
test\step(encode_message($schema, $empty_blob) === $empty_blob_binary, 'empty BLOB encodes as a zero-length TLV');
test\step(decode_message($schema, $empty_blob_binary, true) === $empty_blob, 'empty BLOB remains present after decoding');
$empty_blob_flat = new \Tauria\Schematools\Flaterator($schema, $empty_blob_binary);
test\step($empty_blob_flat->next()->read() === '', 'flaterator reads empty BLOB');
$empty_blob_sequence = array(array('seq_blob' => array('', "\xff")));
$empty_blob_sequence_binary = test\blob_from_hex('860100 860101ff 00');
test\step(encode_message($schema, $empty_blob_sequence) === $empty_blob_sequence_binary, 'empty BLOB in sequence encodes');
test\step(decode_message($schema, $empty_blob_sequence_binary, true) === $empty_blob_sequence, 'empty BLOB in sequence decodes');

$nonfinite = array(
    array('test_float32' => NAN), array('test_float32' => INF), array('test_float32' => -INF),
    array('test_float64' => NAN), array('test_float64' => INF), array('test_float64' => -INF),
);
$nonfinite_hex = 'b21f04ffff7f7f b21f04ffff7fff be1f08ffffffffffffef7f be1f08ffffffffffffefff 00';
test\step(encode_message($schema, $nonfinite) === test\blob_from_hex($nonfinite_hex), 'NaN omission and infinity clamping encode');
$expected_nonfinite = array(
    array('test_float32' => 3.4028234663852886e38), array('test_float32' => -3.4028234663852886e38),
    array('test_float64' => PHP_FLOAT_MAX), array('test_float64' => -PHP_FLOAT_MAX),
);
$nonfinite_binary = test\blob_from_hex($nonfinite_hex);
test\step(decode_message($schema, $nonfinite_binary) === $expected_nonfinite, 'infinity decodes as finite limit');
$wire_nonfinite_hex = 'b21f040000c07f b21f040000807f b21f04000080ff be1f08000000000000f87f be1f08000000000000f07f be1f08000000000000f0ff 00';
$wire_nonfinite_binary = test\blob_from_hex($wire_nonfinite_hex);
test\step(decode_message($schema, $wire_nonfinite_binary) === $expected_nonfinite, 'wire NaN is skipped and infinity is clamped');

$evolved = $schema;
foreach ($evolved as &$row) {
    if ($row['name'] === 'test_float32') { $row['type'] = 'FLOAT64'; }
    if ($row['name'] === 'test_float64') { $row['type'] = 'FLOAT32'; }
}
unset($row);
$message_binary = test\blob_from_hex($message_hex);
$evolved_decoded = decode_message($evolved, $message_binary);
test\step(abs($evolved_decoded[4]['test_float32'] - 12.345) <= 0.0005 && $evolved_decoded[5]['test_float64'] === 12.345678901234567, 'cross-width schema evolution decode');

$policy_reasons = array();
$accept_policy = function(string $reason, array $details) use (&$policy_reasons): bool { $policy_reasons[] = $reason; return false; };
test\step(encode_message($schema, array(array('test_uint8' => 300)), 4096, false, $accept_policy) === test\blob_from_hex('c91fff01 00'), 'permissive UINT8 write clamp');
$uint8_overflow = test\blob_from_hex('c91fac02 00');
test\step(decode_message($schema, $uint8_overflow, false, $accept_policy) === array(array('test_uint8' => 255)), 'permissive UINT8 read clamp');
test\step(count(array_filter($policy_reasons, fn($reason) => $reason === 'SCHEMA_CLAMP_MAX')) === 2, 'PHP clamp callback reasons');
$strict_failed = false;
try { encode_message($schema, array(array('test_uint8' => 300)), 4096, true); } catch (RuntimeException $error) { $strict_failed = true; }
test\step($strict_failed, 'strict UINT8 write clamp veto');
test\step(encode_message($schema, array(array('test_flag' => false)), 4096, false, $accept_policy) === "\0", 'permissive false FLAG omission');
$strict_failed = false;
try { encode_message($schema, array(array('test_flag' => false)), 4096, true); } catch (RuntimeException $error) { $strict_failed = true; }
test\step($strict_failed, 'strict false FLAG omission veto');

test\summary();
