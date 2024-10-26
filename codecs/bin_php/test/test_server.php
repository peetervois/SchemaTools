<?php
include_once '../src/Flaterator.php';
include_once 'test_helpers.php';
include_once 'tauschema_server_schema.php';

$bufsize = 100;

echo " ## Producing a message for flaterator to iterate.\n";
$iter = new Tauria\Schematools\Iterator( $bufsize );

// Write your own message
test\step( ! $iter->next() );
test\step( $iter->write_scope(1) ); // enter Nordpool scope
test\step( $iter->enter_scope() );
test\step( ! $iter->next() );
test\step( $iter->write( 1, "EEST", "UTF8") ); // region is EEST (region)
test\step( ! $iter->next() );
test\step( $iter->write( 2, "EUR", "UTF8") ); // currency is EUR (currency)
test\step( ! $iter->next() );
test\step( $iter->write( 3, "MWh", "UTF8") ); // unit is MWh (unit)
test\step( ! $iter->next() );
test\step( $iter->write( 4, 1713189600, "UINT-32") ); // 15.04.2024 17:00:00 GMT+03:00 (next sync in 1 hour) (next_sync)
test\step( ! $iter->next() );
test\step( $iter->write( 5, 1713132000, "UINT-32") ); // 15.04.2024 01:00:00 GMT+03:00 (time)
test\step( ! $iter->next() );
test\step( $iter->write( 6, 3600, "UINT-32") ); // step 60 minutes in seconds (step)
test\step( ! $iter->next() );
test\step( $iter->write_scope(7) ); // enter Prices scope
test\step( $iter->enter_scope() ); // enterscope/(goto stuffing) -> 
test\step( ! $iter->next() );
test\step( $iter->write( 1, 3.5, "FLOAT-32") ); // (price)
test\step( ! $iter->next() );
test\step( $iter->write( 1, 8.0, "FLOAT-32") ); // (price)
test\step( ! $iter->next() );
test\step( $iter->write( 1, 12.4, "FLOAT-32") ); // (price)
test\step( ! $iter->next() );
test\step( $iter->write( 1, 13.5, "FLOAT-32") ); // (price)
test\step( ! $iter->next() );
test\step( $iter->write( 1, 13.6, "FLOAT-32") ); // (price)
test\step( ! $iter->next() );
test\step( $iter->write_stuffing(20) ); // (price 6 bytes - 300 bytes/50 prices) -> error!
//echo "is_stuffing=" . $iter->is_stuffing() . "\n";
test\step( ! $iter->next() );
//echo "is_stuffing=" . $iter->is_stuffing() . "\n";
//echo "is_eof=" . $iter->is_eof() . "\n";
test\step( ! $iter->next() );
test\step( $iter->write_end() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
test\step( $iter->write_end() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
//echo bin2hex( substr( $iter->message(), 0, 100) ) . "\n";
test\bincomp( $iter->message(), hex2bin("050604454553540a034555520e034d57681204e0321d661604e0511c661a04100e00001d06040000604006040000004106046666464106040000584106049a99594102120000000000000000000000000000000000000303070000000000000000000000") );

echo " ## Flaterator tests \n";

echo "   -- Running the method next \n";
$fl = new Tauria\Schematools\Flaterator( tauschema_flattree\server::$schema, $iter->message() );
$fl->next();
test\step( $fl->tag_s() == "nordpool" );

$fl->next();
test\step( $fl->tag_s() == "" ); // eof

echo "   -- Testing reset \n";
$fl->reset();
//var_dump( $fl );
$fl->next();

echo "\n   -- Testing tag \n\n";
echo "tag_fl=" . $fl->tag_s() . "\n";
test\step( $fl->tag_s() == "nordpool" );

echo " \n  -- Testing goto\n\n";
$fc = $fl->clone();
echo "tag_fc=" . $fc->tag_s() . "\n";
test\step( $fc->go_to("prices")->tag_s() == "prices" );
echo "tag_fc=" . $fc->tag_s() . "\n";

echo "\n   -- Testing read without ID \n\n";
$fc1 = $fc->clone();
echo "tag_fc1=" . $fc1->tag_s() . "\n";

test\step( $fc1->read() == 0 );
echo "read=" . $fc1->read() . "\n";
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

test\step( $fc1->read() == 3.5 );
echo "read=" . $fc1->read() . "\n"; // 3.5
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

test\step( $fc1->read() == 8.0 );
echo "read=" . $fc1->read() . "\n"; // 8.0
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

echo "read=" . $fc1->read() . "\n"; // 12.4 (floating point)
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

test\step( $fc1->read() == 13.5 );
echo "read=" . $fc1->read() . "\n"; // 13.5
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

echo "read=" . $fc1->read() . "\n"; // 13.6 (floating point)
echo "tag_fc1=" . $fc1->tag_s() . "\n";
$fc1->next();

echo " \n  -- Testing read with ID \n\n";
$fc1->reset()->next()->go_to("prices");
$fc2 = $fc1->clone();

test\step( $fc2->read("price") == 3.5 ); // read uses goto function. That's why we read 3.5 as price when in reality we are in prices.
echo "read=" . $fc2->read("price") . "\n"; // 3.5
echo "tag_fc2=" . $fc2->tag_s() . "\n";
$fc2->next();

test\step( $fc2->read("price") == 8.0 );
echo "read=" . $fc2->read("price") . "\n"; // 8.0
echo "tag_fc2=" . $fc2->tag_s() . "\n";

$fc2->next();
echo "read=" . $fc2->read("price") . "\n"; // 12.4 (floating point)
echo "tag_fc2=" . $fc2->tag_s() . "\n";

$fc2->next();
test\step( $fc2->read("price") == 13.5 );
echo "read=" . $fc2->read("price") . "\n"; // 13.5
echo "tag_fc2=" . $fc2->tag_s() . "\n";

$fc2->next();
echo "read=" . $fc2->read("price") . "\n"; // 13.6 (floating point)
echo "tag_fc2=" . $fc2->tag_s() . "\n";

echo "\n   -- Testing writing to stuffing \n\n";
$iter->reset()->next();
test\step( $iter->enter_scope() );
test\step( $iter->go_to_tag(7) );
test\step( $iter->enter_scope() );
test\step( $iter->go_to_stuffing() );
echo "is_stuffing=" . $iter->is_stuffing() . "\n";
test\step( $iter->write( 1, 15, "FLOAT-32") ); // (price)
test\step( ! $iter->next() ); // error?
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );

echo "\n   -- Testing writing above the stuffing length \n\n";
$iter->reset()->next();
test\step( $iter->enter_scope() );
test\step( $iter->go_to_tag(7) );
test\step( $iter->enter_scope() );
echo "TRUE LEN=" . $iter->return_true_len(). "\n";
test\step( $iter->go_to_stuffing() );
echo "TRUE LEN=" . $iter->return_true_len(). "\n";
echo "is_stuffing=" . $iter->is_stuffing() . "\n"; // stuffing length = 14
test\step( $iter->write( 1, 30, "FLOAT-32"), "Can't write over the stuffing length"  ); // (price)
echo "is_stuffing=" . $iter->is_stuffing() . "\n"; // why is stuffing length suddenly 0? stuffing length = 0
test\step( ! $iter->next() ); // error?
test\step( $iter->write( 1, 40, "FLOAT-32"), "Can't write over the stuffing length"  ); // (price)
echo "is_stuffing=" . $iter->is_stuffing() . "\n"; // why is stuffing length suddenly 0? stuffing length = 0
test\step( ! $iter->next() ); // error?
test\step( $iter->write( 1, 50, "FLOAT-32"), "Can't write over the stuffing length. This is supposed to be an error!"  ); // (price)
echo "is_stuffing=" . $iter->is_stuffing() . "\n";// stuffing length = 2
test\step( ! $iter->next() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );

echo "\nDEBUG 1" . $fl->debug_msg() . "\n";

echo "\n   -- Testing replacing current prices with stuffing \n\n";
$iter->reset()->next();
test\step( $iter->enter_scope() );
test\step( $iter->go_to_tag(7) );
test\step( $iter->enter_scope() );
test\step( ! $iter->next() ); // error?
echo "TAG=" . $iter->tag() . "\n";
echo "STUFFING LEN=" . $iter->is_stuffing() . "\n";
test\step( $iter->write_stuffing(25) ); // FIXME: Strange things happening here?
echo "is_stuffing=" . $iter->is_stuffing() . "\n";
test\step( ! $iter->next() ); // error?
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
test\step( $iter->exit_scope() );
test\step( ! $iter->next() );
echo "is_eof=" . $iter->is_eof() . "\n";

// Debug message
echo "\n DEBUG 2" . $fl->debug_msg() . "\n";

test\summary();

?>
