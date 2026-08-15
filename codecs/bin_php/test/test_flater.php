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
$iter->write_scope(8);
$iter->write(2, 0, 'UINT');
$iter->write(1, 'thisisablob', 'BLOB');
$iter->write_end();
$iter->write_end();

$flat = new \Tauria\Schematools\Flaterator(tschema_flattree\device_info::$schema, $iter->message());
$flat->next();
test\step($flat->tag_s() === 'info', 'the generated schema finds info');
test\step($flat->read('info.msglen') === 140, 'flaterator reads UINT from simple TLV');
test\step($flat->read('info.name') === 'device', 'flaterator reads UTF8 from simple TLV');

$schemaRows = tschema_flattree\device_info::$schema;
$findName = function (string $name) use ($schemaRows) {
    foreach ($schemaRows as $index => $row) {
        if ($row['name'] === $name) { return $index; }
    }
    return 0;
};
test\step($findName('info') === 1, 'schema name lookup finds info');
test\step($findName('schrow') > 0, 'schema name lookup finds nested schrow');
test\step($findName('missing') === 0, 'schema name lookup rejects missing names');

$scope = $flat->clone();
test\step($scope->go_to('info.slice')->tag_s() === 'slice', 'go_to enters nested collection');
test\step($scope->read('slice.orig') === 0, 'nested UINT read');
test\step($scope->read('slice.data') === 'thisisablob', 'nested BLOB read');
$before = $flat->tag_s();
$found = $flat->clone()->go_to('info.slice.data');
test\step($before === 'info' && $found->tag_s() === 'data', 'go_to does not move the source flaterator');

$flat->reset();
test\step($flat->next()->tag_s() === 'info', 'reset returns to root scope');
test\step($flat->next()->tag_s() === '', 'next stops after the root collection');
test\summary();

?>
