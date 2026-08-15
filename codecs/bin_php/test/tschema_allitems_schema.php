<?php

/* produced with command:
 $ schemacheck.py --php test/allitems.schema --out-path codecs/bin_php/test/
*/

namespace tschema_flattree;

class allitems
{
  public static $schema=array(
    array("item"=>0,"name"=>"","type"=>"","desc"=>"","sub"=>1,"next"=>-1),
    array("item"=>1000,"name"=>"test_flag","type"=>"FLAG","desc"=>"","sub"=>0,"next"=>2),
    array("item"=>1001,"name"=>"test_bool","type"=>"BOOL","desc"=>"","sub"=>0,"next"=>3),
    array("item"=>1002,"name"=>"test_uint","type"=>"UINT","desc"=>"","sub"=>0,"next"=>4),
    array("item"=>1003,"name"=>"test_sint","type"=>"SINT","desc"=>"","sub"=>0,"next"=>5),
    array("item"=>1004,"name"=>"test_float32","type"=>"FLOAT32","desc"=>"","sub"=>0,"next"=>6),
    array("item"=>1005,"name"=>"test_utf8","type"=>"UTF8","desc"=>"","sub"=>0,"next"=>7),
    array("item"=>1006,"name"=>"test_blob","type"=>"BLOB","desc"=>"","sub"=>0,"next"=>8),
    array("item"=>1007,"name"=>"test_float64","type"=>"FLOAT64","desc"=>"","sub"=>0,"next"=>9),
    array("item"=>10,"name"=>"test_collection","type"=>"COLLECTION","desc"=>"","sub"=>10,"next"=>18),
    array("item"=>1000,"name"=>"a_flag","type"=>"FLAG","desc"=>"","sub"=>0,"next"=>11),
    array("item"=>1001,"name"=>"a_bool","type"=>"BOOL","desc"=>"","sub"=>0,"next"=>12),
    array("item"=>1002,"name"=>"a_uint","type"=>"UINT","desc"=>"","sub"=>0,"next"=>13),
    array("item"=>1003,"name"=>"a_sint","type"=>"SINT","desc"=>"","sub"=>0,"next"=>14),
    array("item"=>1004,"name"=>"a_float32","type"=>"FLOAT32","desc"=>"","sub"=>0,"next"=>15),
    array("item"=>1007,"name"=>"a_float64","type"=>"FLOAT64","desc"=>"","sub"=>0,"next"=>16),
    array("item"=>1005,"name"=>"a_utf8","type"=>"UTF8","desc"=>"","sub"=>0,"next"=>17),
    array("item"=>1006,"name"=>"a_blob","type"=>"BLOB","desc"=>"","sub"=>0,"next"=>0),
    array("item"=>80,"name"=>"test_variadic","type"=>"VARIADIC","desc"=>"","sub"=>19,"next"=>0),
    array("item"=>1000,"name"=>"a_flag","type"=>"FLAG","desc"=>"","sub"=>0,"next"=>20),
    array("item"=>1001,"name"=>"a_bool","type"=>"BOOL","desc"=>"","sub"=>0,"next"=>21),
    array("item"=>1002,"name"=>"a_uint","type"=>"UINT","desc"=>"","sub"=>0,"next"=>22),
    array("item"=>1003,"name"=>"a_sint","type"=>"SINT","desc"=>"","sub"=>0,"next"=>23),
    array("item"=>1004,"name"=>"a_float32","type"=>"FLOAT32","desc"=>"","sub"=>0,"next"=>24),
    array("item"=>1007,"name"=>"a_float64","type"=>"FLOAT64","desc"=>"","sub"=>0,"next"=>25),
    array("item"=>1005,"name"=>"a_utf8","type"=>"UTF8","desc"=>"","sub"=>0,"next"=>26),
    array("item"=>1006,"name"=>"a_blob","type"=>"BLOB","desc"=>"","sub"=>0,"next"=>0)
  );
}

?>
