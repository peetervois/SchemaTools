<?php

require_once __DIR__ . '/../src/encoder.php';
require_once __DIR__ . '/../src/decoder.php';
require_once __DIR__ . '/../src/tlvdump.php';
require_once __DIR__ . '/tschema_device_info_schema.php';
require_once __DIR__ . '/test_helpers.php';

$schema = tschema_flattree\device_info::$schema;
$data = array(
    array('info' => array(
        'msglen' => 140,
        'name' => 'device',
        'slice' => array('orig' => 0, 'data' => 'abc'),
        'schbin' => array(
            array('schrow' => array('idx' => 1, 'name' => 'info')),
        ),
    )),
);

$message = encode_message($schema, $data, 128);
echo tlv_dump($schema, $message);
$expected = test\blob_from_hex('03 058c01 0a06646576696365 23 0900 0603616263 00 27 07 1d01 0a04696e666f 00 00 00 00');
test\step($message === $expected, 'encoded message matches manually written binary blob');
test\step(test\hex_from_blob($expected) === '03058c010a0664657669636523090006036162630027071d010a04696e666f00000000', 'binary blob hexadecimal representation');
$decoded = decode_message($schema, $message);
test\step($decoded === $data, 'complete message encode/decode round trip');
test\step(substr($message, -1) === "\0", 'encoded message ends with root TE');
$tlMessage = "\x01\x00" . $message;
$tlDump = tlv_dump($schema, $tlMessage);
test\step(str_contains($tlDump, '0100') && str_contains($tlDump, 'TL = 0'), 'TL dump shows the control and length');
test\step(decode_message($schema, $tlMessage) === $data, 'complete decoder consumes TL without an application value');
test\summary();
