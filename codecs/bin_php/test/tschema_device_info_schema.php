<?php

/* produced with command:
 $ schemacheck.py --php codecs/bin_c/test/device_info.schema --out-path codecs/bin_php/test/
*/

namespace tschema_flattree;

class device_info
{
  public static $schema=array(
    array("item"=>0,"name"=>"","type"=>"","desc"=>"","sub"=>1,"next"=>-1),
    array("item"=>0,"name"=>"info","type"=>"COLLECTION","desc"=>" Description of the device information.\n\n Client asks for the device information and provides its own information.\n Some generic device configuration activities are included inside info collection.\n\n Server does respond to the request.\n Contains only requested items if exist.\n When the item does not exist, then the server will not\n include it in response.\n","sub"=>2,"next"=>0),
    array("item"=>1,"name"=>"msglen","type"=>"UINT32","desc"=>" maximal supported length of message.\n   use 0 if unlimited or streaming is supported.\n   server shall use the most restrictive value in\n   request or from its own capability.","sub"=>0,"next"=>3),
    array("item"=>2,"name"=>"name","type"=>"UTF8","desc"=>" Device name.","sub"=>0,"next"=>4),
    array("item"=>3,"name"=>"version","type"=>"UTF8","desc"=>" Device version.","sub"=>0,"next"=>5),
    array("item"=>4,"name"=>"serial","type"=>"UINT64","desc"=>" Device serial code.","sub"=>0,"next"=>6),
    array("item"=>5,"name"=>"vendor","type"=>"UTF8","desc"=>" Device vendor information.","sub"=>0,"next"=>7),
    array("item"=>6,"name"=>"schtxt","type"=>"UTF8","desc"=>" The schema as text file.","sub"=>0,"next"=>8),
    array("item"=>7,"name"=>"schurl","type"=>"UTF8","desc"=>" Link to the schema URL for retrieving it from the internet.","sub"=>0,"next"=>9),
    array("item"=>8,"name"=>"slice","type"=>"COLLECTION","desc"=>" slice request of UTF8 items when stream is not possible","sub"=>10,"next"=>14),
    array("item"=>4,"name"=>"id","type"=>"UINT16","desc"=>" {req} {exp} The item tag id from the collection","sub"=>0,"next"=>11),
    array("item"=>2,"name"=>"orig","type"=>"UINT32","desc"=>" The origin of the blob from the full data,\n   count as 0 if omitted.","sub"=>0,"next"=>12),
    array("item"=>3,"name"=>"size","type"=>"UINT32","desc"=>" {req} {exp} Max number of bytes in requested\n   elements. On response it is returned as\n   total number of bytes in the field.","sub"=>0,"next"=>13),
    array("item"=>1,"name"=>"data","type"=>"BLOB","desc"=>" {exp} The data slice returned.\n","sub"=>0,"next"=>0),
    array("item"=>9,"name"=>"schbin","type"=>"VARIADIC","desc"=>" list of schema rows in request and response","sub"=>15,"next"=>24),
    array("item"=>1,"name"=>"schrow","type"=>"COLLECTION","desc"=>" The binary schema row item of flat tree.\n  Only rows with index are included in response when index exists.","sub"=>16,"next"=>0),
    array("item"=>7,"name"=>"idx","type"=>"UINT16","desc"=>" {req}{exp} Index of the row","sub"=>0,"next"=>17),
    array("item"=>1,"name"=>"item","type"=>"UINT16","desc"=>" {exp} Item number in the binary.","sub"=>0,"next"=>18),
    array("item"=>4,"name"=>"type","type"=>"UINT8","desc"=>" {exp} Type number of the item.","sub"=>0,"next"=>19),
    array("item"=>5,"name"=>"sub","type"=>"UINT16","desc"=>" {exp} Flat tree index to first subitem\n   of this item (COLLECTION and VARIADIC).","sub"=>0,"next"=>20),
    array("item"=>6,"name"=>"next","type"=>"UINT16","desc"=>" {exp} Flat tree index to next item at the same scope.","sub"=>0,"next"=>21),
    array("item"=>2,"name"=>"name","type"=>"UTF8","desc"=>" Item name in the code and json.","sub"=>0,"next"=>22),
    array("item"=>3,"name"=>"desc","type"=>"UTF8","desc"=>" Description of the item for engineer to read.","sub"=>0,"next"=>23),
    array("item"=>8,"name"=>"slice","type"=>"COLLECTION","desc"=>" slice request of UTF8 items when stream is not possible.","sub"=>10,"next"=>0),
    array("item"=>10,"name"=>"search","type"=>"COLLECTION","desc"=>" PnP Search command from master","sub"=>25,"next"=>28),
    array("item"=>1,"name"=>"master","type"=>"UINT64","desc"=>" U64, Serial code of the master device broadcasting,\n  when slave does have different number stored, it has to return\n  into un-configured state and store this master's serial.","sub"=>0,"next"=>26),
    array("item"=>2,"name"=>"found","type"=>"UINT64","desc"=>" U64, Serial of slave to be marked as found\n  This slave is allowed to respond with message. Response is expected.","sub"=>0,"next"=>27),
    array("item"=>3,"name"=>"mask","type"=>"UINT64","desc"=>" U64, Serial bit-mask of the device searched\n\n Mask is broadcasted. Value is defined all lowest bits starting from highest set bit.\n Un-configured and not-found devices verify whether the mask bits are a match.\n On match, they signal ACK. On UART bus it may be 0xFF forming short start bit.\n The sending 0xFF results master to receive something random when many devices respond with\n different response delays.\n Master checks if it receives something. Also framing errors are accepted.\n On any match, master will keep the bit, if no match then it does reset the bit.\n Master does repeat search with next bit set.\n On overflow of U64, the serial is known.\n Master sends the found serial code to remove the device from search on current power cycle.\n Master repeats the search.\n When all the bits of the mask are 0 then any not found devices will respond with ACK.\n This is how master does know if there are any devices to be found.\n","sub"=>0,"next"=>0),
    array("item"=>11,"name"=>"uart","type"=>"COLLECTION","desc"=>" Configuring UART or requesting UART configuration info.","sub"=>29,"next"=>33),
    array("item"=>1,"name"=>"address","type"=>"UINT8","desc"=>" address of the device, 0 - un-addressed device","sub"=>0,"next"=>30),
    array("item"=>2,"name"=>"baud","type"=>"UINT32","desc"=>" baud rate of the device\n   9600 - default rate, un-addressed devices\n   19200, 38400, 57600, 115200, 230400, 460800, 921600\n device will respond with settings accepted","sub"=>0,"next"=>31),
    array("item"=>3,"name"=>"parity","type"=>"UINT8","desc"=>" 0 - No parity default and un-addressed, 1 - Odd, 2 -Even","sub"=>0,"next"=>32),
    array("item"=>4,"name"=>"serial","type"=>"UINT64","desc"=>" Master defines that the device must have this serial to\n  accept the uart configuration command.","sub"=>0,"next"=>0),
    array("item"=>12,"name"=>"bootload","type"=>"COLLECTION","desc"=>" Requesting device to enter into bootloader mode","sub"=>34,"next"=>0),
    array("item"=>1,"name"=>"serial","type"=>"UINT64","desc"=>" the serial that must match, response is expected","sub"=>0,"next"=>0)
  );
}

?>
