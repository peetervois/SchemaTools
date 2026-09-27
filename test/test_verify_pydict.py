#!/usr/bin/python3

import sys
import os

sys.path.append( os.path.dirname(os.path.dirname(os.path.realpath(__file__) )))

print( os.path.dirname(os.path.dirname(os.path.realpath(__file__) )))

from schemacheck import SchemaFactory



if __name__ == "__main__":

    factory = SchemaFactory()
    
    factory.loadfile( "nice.schema" )
    
    tests = [{
        'rv':1,
        'sc':[{'set':{ 
                'parameters':{ 
                    'width': 2,
                    'height': 2.1,
                    'depth': -1  
                }
            }}]
    },{
        'rv':-1,
        'sc':[{'par_id':{ 'width':-2.3 }}]
    },{
        'rv':-1,
        'sc':[1,2,3]
    },{
        'rv':1,
        'sc':{'flags':['width','height','depth']}
    },{
        'rv':1,
        'sc':[{'bits':["allright",{"another":True}]}]
    },{
        'rv':1,
        'sc':[{'bits':["allright",{"another":True}]}]
    },{
        'rv':-1,
        'sc':[{'bits':["allright",{"another":True},"notright"]}]
    },{
        'rv':-1,
        'sc':[{'bits':{"allright":True}}]
    },{
        'rv':-1,
        'sc':[{'bits':["allright",1]}]
    },{
        'rv':-1,
        'sc':[{'nohh':'thisdoesnot exist'}]
    },{
        'rv':-1,
        'sc':[{'set':["notexist"]}]
    },{
        'rv':-1,
        'sc':[{'bits':["allright",{"another":3}]}]
    },{
        'dc':"test of any kind of SINT",
        'rv':1,
        'sc':[{'sints':{'sint':-1}}]
    },{
        'dc':"noninteger floating value must be catched ",
        'rv':-1,
        'sc':[{'sints':{'sint':2.3}}]
    },{
        'dc':"string value must be catched ",
        'rv':-1,
        'sc':[{'sints':{'sint':"ahaa"}}]
    },{
        'dc':"test of any kind of UINT",
        'rv':1,
        'sc':[{'uints':{'uint':1}}]
    },{
        'dc':"noninteger floating value must be catched ",
        'rv':-1,
        'sc':[{'uints':{'uint':2.3}}]
    },{
        'dc':"string value must be catched ",
        'rv':-1,
        'sc':[{'uints':{'uint':"1"}}]
    },{
        'dc':"negative value must be catched ",
        'rv':-1,
        'sc':[{'uints':{'uint':-4}}]
    },{
        'dc':"test of any floating point type",
        'rv':1,
        'sc':[{'floats':{'float':1}}]
    },{
        'dc':"string value must be catched ",
        'rv':-1,
        'sc':[{'floats':{'float':"ahaa"}}]
    },{
        'dc':"test of UTF8",
        'rv':1,
        'sc':[{'utf8':"Ärge Ütelge šeda €vs$"}]
    },{
        'dc':"number must be catched",
        'rv':-1,
        'sc':[{'utf8':45}]
    },{
        'dc':"testing blob as string and bytestring",
        'rv':1,
        'sc':[{'blob':{'b1':b'aksdh fhskjfhkdf\x00aksjdakf', 'b2':"alskdjalsfhaksf"}}]
    },{
        'dc':"number must be catched",
        'rv':-1,
        'sc':[{'blob':{'b1':2}}]
    },{
        'dc':"testing None type, must pass",
        'rv':1,
        'sc':[{'blob':{'b1':None}}]
    },{
        'dc':"test if root object under variadic has more than one item",
        'rv':-1,
        'sc':[{'bits':['allright',{'allright':True},{'another':True,'errors':False}]}]
    },{
        'dc':"test if root object under variadic has more than one item #1",
        'rv':1,
        'sc':[{'bits':['allright',{'allright':True},{'another':True},{'errors':False}]}]
    },{
        'dc':"test multiple root scope elements",
        'rv':-1,
        'sc':{'sints':{'sint':-10},'uints':{'uint':20}}
    }]
    
    circ = { "before":11, "after":33 }
    circ["circular"] = circ
    tests.append({'dc':'making circular test','rv':-1,'sc':[{'circular':circ}]})

    circ1 = { "before":11, "after":33 }
    circ2 = { "before":11, "after":33 }
    circ3 = { "before":11, "circular":circ1, "after":33 }
    circ1["circular"] = circ2
    circ2["circular"] = circ3
    tests.append({'dc':'making depth 3 circular test','rv':-1,'sc':[{'circular':circ1}]})
    
    circ1v = { "before":11, "varcirc":[], "after":33 }
    circ2v = { "before":11, "varcirc":[], "after":33 }
    circ3v = { "before":11, "varcirc":[], "after":33 }
    circ1v["varcirc"].append({ "circular":circ2v})
    circ2v["varcirc"].append({ "circular":circ3v})
    circ3v["varcirc"].append({ "circular":circ1v})
    tests.append({'dc':'making depth 3 variadic circular test','rv':-1,'sc':[{'circular':circ1v}]})
    
    
    def verify_comment_derived( fact : SchemaFactory ) -> bool:
        if fact.root.subitems['derivecomment'].subitems['commentbase'].desc != "\nwithcomment" :
            print("error: comment not derived")
            return False
        return True
    
    tests.extend([{
        'dc':"deriving comments",
        'fn':verify_comment_derived
    }])
    
    def verify_flattree( fact : SchemaFactory ) -> bool:
        tree = fact.generate_flat_tree()
        for i in tree :
            print( i )
        return True

    tests.extend([{
        'dc':"producing flat tree",
        'fn':verify_flattree
    }])

    def verify_circular_1( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return not stringfactory.loadstring(
        """
        circular : COLLECTION = 1
            except : circular = 1
        :END
        """
        ) 
        
    def verify_circular_2( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return not stringfactory.loadstring(
        """
        circular : COLLECTION = 1
            .circular = 1
        :END
        """
        ) 
        
    def verify_circular_3( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return not stringfactory.loadstring(
        """
        circular : COLLECTION = 1
            aga : VARIADIC = 4
                .circular = 2
            :END
        :END
        """
        ) 
        
    def name_c_macros( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        rv = stringfactory.loadstring(
        """
        cular : COLLECTION = 3
            aga : BLOB = 2
        :END
        two : COLLECTION = 4
          three : COLLECTION = 1
            four : COLLECTION = 2
                five : BOOL = 1   # this is five
                        # this is second line of five's comment
                        # and this is third line of comment
                six : BOOL = 2 
            :END
            seven : BOOL = 1
          :END
          eight : BOOL = 23456        # this is eight
                # and the description continues
                # which is very nice
        :END
        """
        )
        print( stringfactory.set_schema_name("my_string_schema").produce_php_flattree() )
        print( stringfactory.set_schema_name("my_string_schema").produce_c_flattree('') )
        print( stringfactory.set_schema_name("my_string_schema").produce_h_flattree('') )
        return rv

    def reject_reserved_te_item( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return not stringfactory.loadstring("flag : FLAG = 0")

    def reject_reserved_tl_item( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return not stringfactory.loadstring("value : UINT16 = 0")

    def accept_tag_zero_tlv_and_tc( fact : SchemaFactory ) -> bool:
        stringfactory = SchemaFactory()
        return stringfactory.loadstring("scope : COLLECTION = 0\n    blob : BLOB = 0\n:END")

        
    tests.extend([{
        'dc':"rejecting schema FLAG that would encode TE",
        'fn':reject_reserved_te_item
    },{
        'dc':"rejecting schema TV that would encode TL",
        'fn':reject_reserved_tl_item
    },{
        'dc':"accepting tag zero TLV while retaining normal TC",
        'fn':accept_tag_zero_tlv_and_tc
    },{
        'dc':"testing circular schema suppression case 1",
        'fn':verify_circular_1
    },{
        'dc':"testing circular schema suppression case 2",
        'fn':verify_circular_2
    },{
        'dc':"testing circular schema suppression case 3",
        'fn':verify_circular_3
    },{
        'dc':"testing name_c_macros",
        'fn':name_c_macros
    }])

    
    num_tests = 0
    num_fails = 0
    for i in tests :
        num_tests += 1
        #if num_tests == 26 :
        #    print(" do break ")
        if 'dc' in i :
            print( " --- " + i['dc'] )
        if 'sc' in i :
            print( i['sc'] )
            if factory.pydict(i['sc'], inf=True) == i['rv'] :
                print( "Passed" )
            else:
                print( "  ***  F A I L E D   ***  ")
                num_fails += 1
            print( i['sc'] )
        if 'fn' in i :
            if i['fn']( factory ) :
                print( "Passed" )
            else:
                print( "  ***  F A I L E D   ***  ")
                num_fails += 1
        print()
    
    print(" --- testing partial schema")
    partfactory = SchemaFactory()
    partfactory.loadfile( "partial.schema" )
    verify_flattree( partfactory )
    print()
    
    print(" --- testing php flat tree ")
    print( partfactory.produce_php_flattree() )
        
    print(" --- testing C flat tree ")
    print( partfactory.produce_h_flattree('') )
    print("")
    print( partfactory.produce_c_flattree('') )   
        
    print()
    print(     "--------------------------------")
    print(     "     Number of tests ran: {}".format(num_tests))
    print(     "  Number of tests failed: {}".format(num_fails))
    if num_fails :
        print( "                          ^^^^^")
    print(     "--------------------------------")
