<?php

require_once __DIR__ . '/../src/encoder.php';
require_once __DIR__ . '/../src/decoder.php';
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
$decoded = decode_message($schema, $message);
test\step($decoded === $data, 'complete message encode/decode round trip');
test\step(substr($message, -1) === "\0", 'encoded message ends with root TE');
test\summary();
