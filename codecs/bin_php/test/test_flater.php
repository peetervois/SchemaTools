<?php

require_once __DIR__ . '/../src/Iterator.php';
require_once __DIR__ . '/../src/Flaterator.php';
require_once __DIR__ . '/tschema_device_info_schema.php';
require_once __DIR__ . '/test_helpers.php';

$size = 128;
$iter = new \Tauria\Schematools\Iterator($size);
$iter->next();
$iter->write_scope(0);
$iter->write(1, 140, 'UINT');
$iter->write(2, 'device', 'UTF8');
$iter->write_end();

$flat = new \Tauria\Schematools\Flaterator(tschema_flattree\device_info::$schema, $iter->message());
$flat->next();
test\step($flat->tag_s() === 'info', 'the generated schema finds info');
test\step($flat->read('info.msglen') === 140, 'flaterator reads UINT from simple TLV');
test\step($flat->read('info.name') === 'device', 'flaterator reads UTF8 from simple TLV');
test\summary();

?>
