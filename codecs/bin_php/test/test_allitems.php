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
