<?php

/* produced with command:
 $ ./../../../schemacheck.py --php server.schema --out-path=./
*/

namespace tauschema_flattree;

class server
{
  public static $schema=array(
    array("item"=>0,"name"=>"","type"=>"","desc"=>"","sub"=>1,"next"=>-1),
    array("item"=>1,"name"=>"nordpool","type"=>"COLLECTION","desc"=>"","sub"=>2,"next"=>0),
    array("item"=>1,"name"=>"region","type"=>"UTF8","desc"=>" {req} Specify region code for prices fields below. Must be set. Overwrites global timezone based on region (same as session->timezone)","sub"=>0,"next"=>3),
    array("item"=>2,"name"=>"currency","type"=>"UTF8","desc"=>" Set currency for returned prices. Returns default currency if left empty","sub"=>0,"next"=>4),
    array("item"=>3,"name"=>"unit","type"=>"UTF8","desc"=>" Returns unit for returned prices. Currenctly only value is \"MWh\"","sub"=>0,"next"=>5),
    array("item"=>4,"name"=>"next_sync","type"=>"UINT-32","desc"=>"\n time for next look for prices","sub"=>0,"next"=>6),
    array("item"=>5,"name"=>"time","type"=>"UINT-32","desc"=>" Time of first price\n in - client requests start from specific time\n    0 if to start from today's first price\n out - server provides time of first price","sub"=>0,"next"=>7),
    array("item"=>6,"name"=>"step","type"=>"UINT-32","desc"=>" Current step is 60 minutes (Future 15 minutes?)","sub"=>0,"next"=>8),
    array("item"=>7,"name"=>"prices","type"=>"VARIADIC","desc"=>"","sub"=>9,"next"=>0),
    array("item"=>1,"name"=>"price","type"=>"FLOAT-32","desc"=>"","sub"=>0,"next"=>10),
    array("item"=>0,"name"=>"blank","type"=>"BLOB","desc"=>"","sub"=>0,"next"=>0)
  );
}

?>
