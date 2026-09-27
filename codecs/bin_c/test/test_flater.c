#include "testmain.h"
#include "../src/tschema_flaterator.h"
#include "tschema_device_info_schema.h"

static bool accept_empty_scope( tsch_flater_t *flat )
{
    return flat != NULL;
}

static unsigned rewind_callback_count;
static tsch_flater_error_reason_t rewind_callback_reason;

static bool rewind_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... )
{
    rewind_callback_count++;
    rewind_callback_reason = reason;
    if( reason == TSCH_FLATER_SCHEMA_UNKNOWN_ITEM ) { (void)tsch_flater_reset( flat ); }
    return false;
}

static bool flater_state_is_equal( const tsch_flater_t *left, const tsch_flater_t *right )
{
    bool equal = (left->tree.row.schema == right->tree.row.schema) && (left->tree.row.item == right->tree.row.item) && (left->tree.row.name == right->tree.row.name) && (left->tree.row.desc == right->tree.row.desc);
    equal = equal && (left->tree.row.ntype == right->tree.row.ntype) && (left->tree.row.sub == right->tree.row.sub) && (left->tree.row.next == right->tree.row.next);
    equal = equal && (left->tree.idx == right->tree.idx) && (left->tree.first == right->tree.first) && (left->tree.scope_type == right->tree.scope_type);
    equal = equal && (left->iter.blob.buf == right->iter.blob.buf) && (left->iter.blob.len == right->iter.blob.len) && (left->iter.idx == right->iter.idx) && (left->iter.next == right->iter.next);
    equal = equal && (left->iter.val == right->iter.val) && (left->iter.tag == right->iter.tag) && (left->iter.vlen == right->iter.vlen) && (left->iter.lc == right->iter.lc) && (left->iter.trust_tl == right->iter.trust_tl) && (left->iter.status == right->iter.status);
    equal = equal && (left->error_cb == right->error_cb) && (left->root == right->root) && (left->has_errors == right->has_errors) && (left->largest_tag == right->largest_tag) && (left->sequence_boundary == right->sequence_boundary);
    return equal;
}

bool test_flater( void )
{
    uint8_t buf[100];   // the message to flaterate
    tsch_blob_t msg = { .buf = buf, .len = sizeof(buf) };
    char errorbuf[500];   // temporary error message

    {
        printf( "\n### Producing message for flaterator to iterate \n\n" );

        tsch_iter_t iter_ini;
        test( tsch_iter_init_output( &iter_ini, msg ) == &iter_ini, LINE( "message output initialization failed" ) );
        tsch_iter_t iter = iter_ini;
        tsch_iter_t info;
        tsch_iter_t slice;
        uint32_t u32;

        test( tsch_iter_write_scope( &info, &iter, 0 ), LINE( "" ) );
        u32 = 100;
        test( tsch_iter_write( &info, 1, &u32 ), LINE("") );
        test( tsch_iter_is_end( &info ), LINE( "" ) );
        test( tsch_iter_write_scope( &slice, &info, 8 ), LINE( "" ) );
        u32 = 0;
        test( tsch_iter_write( &slice, 2, &u32 ), LINE("") );
        test( tsch_iter_is_end( &slice ), LINE( "" ) );
        test( tsch_iter_write( &slice, 1, "thisisablob"), LINE(""));
        test( tsch_iter_is_end( &slice ), LINE( "" ) );
        test( tsch_iter_write_end( &slice, &info ), LINE( "" ) );
        test( !tsch_iter_is_ok( &slice ) && tsch_iter_is_end( &info ), LINE( "" ) );
        test( tsch_iter_write_end( &info, &iter ), LINE( "" ) );
        test( !tsch_iter_is_ok( &info ) && tsch_iter_is_end( &iter ), LINE( "" ) );
        HEXCOMP( buf,
            "03,05,64,23,09,00,06,0b,74,68,69,73,69,73,61,62,6c,6f,62,00,00,00",
            LINE("") );
    }

    {
        printf( "\n### Flaterator tests.\n\n" );

        printf( "   -- Running the method next \n" );
        tsch_schema_t devinfo_schema;
        tsch_flater_t fl;
        char *tag_x;

        test( !tsch_flater_next( NULL ), LINE( "null flaterator must not advance" ) );
        tsch_schema_init( &devinfo_schema, tschema_device_info_flatrows );

        printf( "   -- Testing schema name binary search \n" );
        test( tsch_schema_name_n( &devinfo_schema, "data" ) == TSCH_NAM_DEVICE_INFO__info_slice_data, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "info" ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "schrow" ) == TSCH_NAM_DEVICE_INFO__info_schbin_schrow, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "version" ) == TSCH_NAM_DEVICE_INFO__info_version, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "missing" ) == 0, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "sch" ) == 0, LINE( "" ) );
        test( tsch_schema_name_n( NULL, "info" ) == 0, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, NULL ) == 0, LINE( "" ) );

        tsch_size_t name_offset = 0;
        char *previous_name = NULL;
        while( name_offset < devinfo_schema.names.len )
        {
            char *name = (char*)&devinfo_schema.names.buf[name_offset];
            tsch_size_t available = devinfo_schema.names.len - name_offset;
            tsch_size_t name_len = strnlen( name, available );
            test( name_len < available, LINE( "generated name is not terminated" ) );
            if( name_len == available ) break;
            if( previous_name != NULL ) test( strcmp( previous_name, name ) < 0, LINE( "generated names are not sorted" ) );
            test( tsch_schema_name_n( &devinfo_schema, name ) == name_offset, LINE( "generated name was not found" ) );
            previous_name = name;
            name_offset += name_len + 1;
        }
        test( name_offset == devinfo_schema.names.len, LINE( "generated names table is malformed" ) );

        uint8_t malformed_names[] = { 0, 'a', 0, 'b' };
        tsch_schema_t malformed_schema = {
            .names = {
                .buf = malformed_names,
                .len = sizeof(malformed_names)
            }
        };
        test( tsch_schema_name_n( &malformed_schema, "b" ) == 0, LINE( "" ) );

        printf( "   -- Testing schema-only flat-tree iterator \n" );
        uint8_t tree_rows[] = {
            0, 0, TSCH_NONE,       5,  0,
            1, 1, TSCH_UINT8,      0, 10,
            2, 2, TSCH_COLLECTION, 20, 15,
            3, 3, TSCH_BOOL,       0,  0,
            7, 4, TSCH_UINT16,     0, 25,
            8, 5, TSCH_VARIADIC,   0,  0
        };
        tsch_schema_t tree_schema = { .rows = { .buf = tree_rows, .len = sizeof(tree_rows) } };
        tsch_treeiter_t tree;
        test( !tsch_treeiter_init( NULL, &tree_schema ), LINE( "null tree iterator must be rejected" ) );
        test( !tsch_treeiter_init( &tree, NULL ), LINE( "null tree schema must be rejected" ) );
        test( tsch_treeiter_init( &tree, &tree_schema ), LINE( "root tree iterator initialization failed" ) );
        test( (tree.idx == TSCH_NOTHING) && (tree.first == 5) && (tree.scope_type == TSCH_NONE), LINE( "root tree iterator state is incorrect" ) );
        test( tsch_treeiter_next( &tree ) && (tree.idx == 5) && (tree.row.item == 1) && (tree.row.name == 1), LINE( "first root tree row is incorrect" ) );
        test( tsch_treeiter_next( &tree ) && (tree.idx == 10) && (tree.row.item == 2) && (tree.row.name == 2), LINE( "second root tree row is incorrect" ) );
        test( tsch_treeiter_next( &tree ) && (tree.idx == 15) && (tree.row.item == 3) && (tree.row.name == 3), LINE( "tree iteration must skip the nested subtree" ) );
        test( !tsch_treeiter_next( &tree ) && (tree.idx == 0), LINE( "root tree iterator end state is incorrect" ) );
        test( !tsch_treeiter_next( &tree ) && (tree.idx == 0), LINE( "tree iterator must remain at end" ) );
        test( !tsch_treeiter_next( NULL ), LINE( "null tree iterator must not advance" ) );
        test( tsch_treeiter_reset( &tree ) == &tree, LINE( "tree reset must return its argument" ) );
        test( (tree.idx == TSCH_NOTHING) && tsch_treeiter_next( &tree ) && (tree.idx == 5), LINE( "tree reset did not restore the first row" ) );
        test( tsch_treeiter_reset( NULL ) == NULL, LINE( "null tree reset must return null" ) );

        test( tsch_treeiter_go_to_name( &tree, 2 ) && (tree.idx == 10) && (tree.row.item == 2), LINE( "tree name lookup failed" ) );
        tsch_treeiter_t unchanged_tree = tree;
        test( !tsch_treeiter_go_to_name( &tree, 99 ), LINE( "missing tree name lookup must fail" ) );
        test( (tree.idx == unchanged_tree.idx) && (tree.row.item == unchanged_tree.row.item) && (tree.row.name == unchanged_tree.row.name), LINE( "failed tree name lookup changed position" ) );
        test( tsch_treeiter_go_to_tag( &tree, 3 ) && (tree.idx == 15) && (tree.row.name == 3), LINE( "tree tag lookup failed" ) );
        unchanged_tree = tree;
        test( !tsch_treeiter_go_to_tag( &tree, 99 ), LINE( "missing tree tag lookup must fail" ) );
        test( (tree.idx == unchanged_tree.idx) && (tree.row.item == unchanged_tree.row.item) && (tree.row.name == unchanged_tree.row.name), LINE( "failed tree tag lookup changed position" ) );
        test( !tsch_treeiter_go_to_name( NULL, 2 ) && !tsch_treeiter_go_to_tag( NULL, 2 ), LINE( "null tree lookup must fail" ) );
        tsch_treeiter_t invalid_tree = { 0 };
        test( !tsch_treeiter_next( &invalid_tree ) && !tsch_treeiter_go_to_name( &invalid_tree, 2 ), LINE( "uninitialized tree iterator must be rejected" ) );

        test( tsch_treeiter_go_to_name( &tree, 2 ), LINE( "scope row lookup failed" ) );
        unchanged_tree = tree;
        tsch_treeiter_t child_tree;
        test( tsch_treeiter_enter_scope( &child_tree, &tree ), LINE( "tree child scope entry failed" ) );
        test( (tree.idx == unchanged_tree.idx) && (tree.row.item == unchanged_tree.row.item), LINE( "tree child entry changed parent" ) );
        test( (child_tree.idx == TSCH_NOTHING) && (child_tree.first == 20) && (child_tree.scope_type == TSCH_COLLECTION), LINE( "tree child scope state is incorrect" ) );
        test( tsch_treeiter_next( &child_tree ) && (child_tree.idx == 20) && (child_tree.row.item == 7), LINE( "first tree child row is incorrect" ) );
        test( tsch_treeiter_next( &child_tree ) && (child_tree.idx == 25) && (child_tree.row.item == 8), LINE( "second tree child row is incorrect" ) );
        test( !tsch_treeiter_next( &child_tree ) && (child_tree.idx == 0), LINE( "tree child end state is incorrect" ) );
        (void)tsch_treeiter_reset( &child_tree );
        test( tsch_treeiter_go_to_tag( &child_tree, 8 ), LINE( "nested tree scope lookup failed" ) );
        tsch_treeiter_t empty_tree;
        test( tsch_treeiter_enter_scope( &empty_tree, &child_tree ), LINE( "empty tree scope entry failed" ) );
        test( (empty_tree.idx == TSCH_NOTHING) && (empty_tree.first == 0) && (empty_tree.scope_type == TSCH_VARIADIC), LINE( "empty tree scope state is incorrect" ) );
        test( !tsch_treeiter_next( &empty_tree ) && (empty_tree.idx == 0), LINE( "empty tree scope must end immediately" ) );

        test( tsch_treeiter_go_to_tag( &tree, 1 ), LINE( "primitive tree row lookup failed" ) );
        tsch_treeiter_t rejected_child = child_tree;
        tsch_treeiter_t rejected_before = rejected_child;
        test( !tsch_treeiter_enter_scope( &rejected_child, &tree ), LINE( "primitive tree row must not be entered" ) );
        test( (rejected_child.idx == rejected_before.idx) && (rejected_child.first == rejected_before.first) && (rejected_child.row.item == rejected_before.row.item), LINE( "failed tree scope entry changed child" ) );
        tsch_treeiter_t invalid_parent = { .idx = 1, .row = { .ntype = TSCH_COLLECTION } };
        test( !tsch_treeiter_enter_scope( &rejected_child, &invalid_parent ), LINE( "tree scope without schema must be rejected" ) );
        test( !tsch_treeiter_enter_scope( &tree, &tree ), LINE( "aliased tree child and parent must be rejected" ) );
        test( !tsch_treeiter_enter_scope( NULL, &tree ) && !tsch_treeiter_enter_scope( &rejected_child, NULL ), LINE( "null tree scope arguments must be rejected" ) );

        uint8_t malformed_tree_rows[] = { 0, 0, TSCH_NONE, 99, 0 };
        tsch_schema_t malformed_tree_schema = { .rows = { .buf = malformed_tree_rows, .len = sizeof(malformed_tree_rows) } };
        test( tsch_treeiter_init( &tree, &malformed_tree_schema ), LINE( "malformed child index must not prevent root initialization" ) );
        test( !tsch_treeiter_next( &tree ) && (tree.idx == 0), LINE( "malformed child row must stop tree iteration safely" ) );

        printf( "   -- Testing bounded schema string copy \n" );
        uint8_t schema_strings_data[] = { 'a', 'l', 'p', 'h', 'a', 0, 'x' };
        tsch_blob_t schema_strings = {
            .buf = schema_strings_data,
            .len = sizeof(schema_strings_data)
        };
        char copied_name[8];
        test( tsch_schema_str( &schema_strings, copied_name, sizeof(copied_name), 0 ) == 5, LINE( "" ) );
        test( strcmp( copied_name, "alpha" ) == 0, LINE( "" ) );

        struct {
            char name[4];
            uint8_t guard;
        } short_copy = { .guard = 0xa5 };
        test( tsch_schema_str( &schema_strings, short_copy.name, sizeof(short_copy.name), 0 ) == 5, LINE( "" ) );
        test( strcmp( short_copy.name, "alp" ) == 0, LINE( "" ) );
        test( short_copy.guard == 0xa5, LINE( "schema string copy exceeded destination" ) );
        test( schema_strings_data[3] == 'h', LINE( "schema string storage was modified" ) );

        copied_name[0] = 'x';
        test( tsch_schema_str( &schema_strings, copied_name, sizeof(copied_name), schema_strings.len ) == 0,
            LINE( "invalid schema string offset must fail" ) );
        test( copied_name[0] == 0, LINE( "failed schema string copy must clear destination" ) );
        copied_name[0] = 'x';
        test( tsch_schema_str( &schema_strings, copied_name, sizeof(copied_name), 6 ) == 0,
            LINE( "unterminated schema string must fail" ) );
        test( copied_name[0] == 0, LINE( "unterminated schema string must clear destination" ) );

        char zero_length_destination = 'x';
        test( tsch_schema_str( &schema_strings, &zero_length_destination, 0, 0 ) == 0, LINE( "" ) );
        test( zero_length_destination == 'x', LINE( "zero-length destination was modified" ) );
        copied_name[0] = 'x';
        test( tsch_schema_str( NULL, copied_name, sizeof(copied_name), 0 ) == 0, LINE( "" ) );
        test( copied_name[0] == 0, LINE( "invalid source must clear destination" ) );
        test( tsch_schema_str( &schema_strings, NULL, sizeof(copied_name), 0 ) == 0, LINE( "" ) );

        printf( "   -- Testing unknown schema items \n" );
        uint8_t unknown_items[] = {
            0xfc, 0x01, 0xf9, 0x01, 0x07, 0xf6, 0x01, 0x01, 0xaa,
            0xf3, 0x01, 0x04, 0x00,
            0x03, 0x05, 0x01, 0x00, 0x00
        };
        tsch_blob_t unknown_message = { .buf = unknown_items, .len = sizeof(unknown_items) };
        tsch_flater_t unknown_flat;
        test( tsch_flater_init_input( &unknown_flat, &devinfo_schema, unknown_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &unknown_flat ), LINE( "permissive iteration must advance to the next schema-described item" ) );
        test( unknown_flat.tree.idx != 0 && tsch_flater_tag_n( &unknown_flat ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( unknown_flat.iter.tag == 0 && unknown_flat.iter.lc == 3, LINE( "" ) );
        test( unknown_flat.has_errors, LINE( "unknown item must set sticky error state" ) );
        test( tsch_flater_init_input( &unknown_flat, &devinfo_schema, unknown_message, tsch_flater_strict_error_cb ), LINE( "" ) );
        test( tsch_flater_next( &unknown_flat ), LINE( "strict policy must also skip schema-unknown items" ) );
        test( unknown_flat.has_errors && (unknown_flat.iter.tag == 0) && (unknown_flat.iter.lc == 3), LINE( "strict unknown-item diagnostics failed" ) );

        rewind_callback_count = 0;
        test( tsch_flater_init_input( &unknown_flat, &devinfo_schema, unknown_message, rewind_error_cb ), LINE( "rewind callback initialization failed" ) );
        test( !tsch_flater_next( &unknown_flat ), LINE( "callback iterator rewind must stop traversal" ) );
        test( (rewind_callback_count == 2) && (rewind_callback_reason == TSCH_FLATER_UNSAFE_WIRE_STRUCTURE) && unknown_flat.has_errors, LINE( "callback iterator rewind diagnostics failed" ) );

        uint8_t tl_items[] = { 0x01, 0x00, 0x03, 0x00, 0x00 };
        tsch_blob_t tl_message = { .buf = tl_items, .len = sizeof(tl_items) };
        tsch_flater_t tl_flat;
        test( tsch_flater_init_input( &tl_flat, &devinfo_schema, tl_message, NULL ) && tsch_flater_next( &tl_flat ), LINE("TL-aware flaterator iteration failed") );
        test( (tsch_flater_tag_n( &tl_flat ) == TSCH_NAM_DEVICE_INFO__info) && tsch_flater_has_sequence_boundary( &tl_flat ) && !tl_flat.has_errors, LINE("TL must be hidden from schema lookup and retained as a boundary") );
        tsch_flater_t tl_found;
        test( tsch_flater_init_input( &tl_flat, &devinfo_schema, tl_message, NULL ) && (tsch_flater_go_to( &tl_found, &tl_flat, TSCH_NAM_DEVICE_INFO__info ) == &tl_found), LINE("TL-aware direct lookup failed") );
        test( (tsch_flater_tag_n( &tl_found ) == TSCH_NAM_DEVICE_INFO__info) && tsch_flater_has_sequence_boundary( &tl_found ) && !tl_found.has_errors, LINE("direct lookup must validate and hide TL") );
        tl_items[1] = 1;
        test( tsch_flater_init_input( &tl_flat, &devinfo_schema, tl_message, tsch_flater_strict_error_cb ) && tsch_flater_next( &tl_flat ), LINE("invalid TL must not prevent safe sequential traversal") );
        test( (tsch_flater_tag_n( &tl_flat ) == TSCH_NAM_DEVICE_INFO__info) && tsch_flater_has_sequence_boundary( &tl_flat ) && tl_flat.has_errors, LINE("invalid TL diagnostics failed") );

        uint8_t trusted_scope_items[] = { 0x03, 0x23, 0x01, 0x02, 0x05, 0x80, 0x00, 0x0a, 0x01, 'A', 0x00, 0x00 };
        tsch_blob_t trusted_scope_message = { .buf = trusted_scope_items, .len = sizeof(trusted_scope_items) };
        tsch_flater_t trusted_flat;
        tsch_flater_t trusted_child;
        test( tsch_flater_trust_tl( NULL ) == NULL, LINE("null flaterator cannot enable TL trust") );
        test( tsch_flater_init_input( &trusted_flat, &devinfo_schema, trusted_scope_message, NULL ) && (tsch_flater_trust_tl( &trusted_flat ) == &trusted_flat) && (trusted_flat.iter.trust_tl == 1), LINE("flaterator must forward TL trust to its iterator") );
        test( tsch_flater_next( &trusted_flat ) && (tsch_flater_tag_n( &trusted_flat ) == TSCH_NAM_DEVICE_INFO__info), LINE("trusted flaterator must expose the parent collection") );
        test( tsch_flater_enter_scope( &trusted_child, &trusted_flat ) && (trusted_child.iter.trust_tl == 1) && tsch_flater_next( &trusted_child ) && (tsch_flater_tag_n( &trusted_child ) == TSCH_NAM_DEVICE_INFO__info_slice), LINE("entered flaterator must inherit TL trust") );
        test( tsch_flater_next( &trusted_child ) && (tsch_flater_tag_n( &trusted_child ) == TSCH_NAM_DEVICE_INFO__info_name) && !trusted_flat.has_errors, LINE("trusted child must jump over TL-covered collection contents") );
        test( (tsch_flater_reset( &trusted_child ) == &trusted_child) && (trusted_child.iter.trust_tl == 1), LINE("flaterator reset must retain TL trust") );

        tsch_flater_t safe_flat;
        tsch_flater_t safe_child;
        test( tsch_flater_init_input( &safe_flat, &devinfo_schema, trusted_scope_message, NULL ) && tsch_flater_next( &safe_flat ) && tsch_flater_enter_scope( &safe_child, &safe_flat ) && tsch_flater_next( &safe_child ), LINE("default flaterator must reach the nested collection") );
        test( !tsch_flater_next( &safe_child ) && safe_flat.has_errors, LINE("default flaterator must reject malformed TL-covered contents") );

        uint8_t recoverable_malformed_items[] = { 0x03, 0x04, 0x0a, 0x01, 'A', 0x00, 0x00 };
        tsch_blob_t recoverable_malformed_message = { .buf = recoverable_malformed_items, .len = sizeof(recoverable_malformed_items) };
        test( tsch_flater_init_input( &unknown_flat, &devinfo_schema, recoverable_malformed_message, tsch_flater_strict_error_cb ) && tsch_flater_next( &unknown_flat ), LINE( "recoverable malformed root iteration failed" ) );
        tsch_flater_t malformed_scope;
        test( tsch_flater_enter_scope( &malformed_scope, &unknown_flat ) && tsch_flater_next( &malformed_scope ), LINE( "recoverable malformed item must be skipped within the same next call" ) );
        test( (tsch_flater_tag_n( &malformed_scope ) == TSCH_NAM_DEVICE_INFO__info_name) && malformed_scope.root->has_errors, LINE( "recoverable malformed traversal diagnostics failed" ) );

        printf( "   -- Testing duplicate COLLECTION tags \n" );
        uint8_t duplicate_collection[] = {
            0x03,
            0x05, 0x01,
            0x0a, 0x01, 'A',
            0x05, 0x02,
            0x00,
            0x00
        };
        tsch_blob_t duplicate_message = {
            .buf = duplicate_collection,
            .len = sizeof(duplicate_collection)
        };
        tsch_flater_t duplicate_flat;
        test( tsch_flater_init_input( &duplicate_flat, &devinfo_schema, duplicate_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &duplicate_flat ), LINE( "collection iteration failed" ) );
        test( tsch_flater_tag_n( &duplicate_flat ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        tsch_flater_t duplicate_info;
        test( tsch_flater_enter_scope( &duplicate_info, &duplicate_flat ), LINE( "" ) );
        test( tsch_flater_next( &duplicate_info ), LINE( "first collection item iteration failed" ) );
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        test( tsch_flater_next( &duplicate_info ), LINE( "second collection item iteration failed" ) );
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_name, LINE( "" ) );
        test( tsch_flater_next( &duplicate_info ), LINE( "permissive duplicate iteration failed" ) );
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_msglen,
            LINE( "permissive mode may accept duplicate COLLECTION tags" ) );
        test( tsch_flater_init_input( &duplicate_flat, &devinfo_schema, duplicate_message, tsch_flater_strict_error_cb ), LINE( "" ) );
        test( tsch_flater_next( &duplicate_flat ) && tsch_flater_enter_scope( &duplicate_info, &duplicate_flat ), LINE( "strict collection entry failed" ) );
        test( tsch_flater_next( &duplicate_info ) && tsch_flater_next( &duplicate_info ), LINE( "strict collection prefix iteration failed" ) );
        test( !tsch_flater_next( &duplicate_info ), LINE( "strict duplicate iteration must report that it did not advance" ) );
        test( duplicate_info.root->has_errors, LINE( "strict mode must report a duplicate COLLECTION tag" ) );

        printf( "   -- Testing repeated VARIADIC tags \n" );
        uint8_t variadic_rows[] = {
            0, 0, 0, 5, 0,
            0, 1, 15, 10, 0,
            9, 2, 16, 15, 0,
            1, 3, 15, 0, 0
        };
        tsch_schema_t variadic_schema = {
            .rows = {
                .buf = variadic_rows,
                .len = sizeof(variadic_rows)
            }
        };
        uint8_t repeated_variadic[] = {
            0x03,
            0x27,
            0x07, 0x00,
            0x07, 0x00,
            0x00,
            0x00,
            0x00
        };
        tsch_blob_t variadic_message = {
            .buf = repeated_variadic,
            .len = sizeof(repeated_variadic)
        };
        tsch_flater_t variadic_flat;
        test( tsch_flater_init_input( &variadic_flat, &variadic_schema, variadic_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &variadic_flat ), LINE( "outer variadic iteration failed" ) );
        test( tsch_flater_tag_n( &variadic_flat ) == 1, LINE( "" ) );
        tsch_flater_t info_flat;
        test( tsch_flater_enter_scope( &info_flat, &variadic_flat ), LINE( "" ) );
        test( tsch_flater_next( &info_flat ), LINE( "nested variadic iteration failed" ) );
        test( tsch_flater_tag_n( &info_flat ) == 2, LINE( "" ) );
        tsch_flater_t schbin_flat;
        test( tsch_flater_enter_scope( &schbin_flat, &info_flat ), LINE( "" ) );
        test( tsch_flater_next( &schbin_flat ), LINE( "first repeated variadic iteration failed" ) );
        test( tsch_flater_tag_n( &schbin_flat ) == 3, LINE( "" ) );
        test( tsch_flater_next( &schbin_flat ), LINE( "second repeated variadic iteration failed" ) );
        test( tsch_flater_tag_n( &schbin_flat ) == 3,
            LINE( "VARIADIC must accept repeated tags" ) );

        tsch_treeiter_t schema_root;
        test( tsch_treeiter_init( &schema_root, &variadic_schema ), LINE( "" ) );
        test( tsch_treeiter_go_to_name( &schema_root, 1 ), LINE( "schema-only root lookup failed" ) );
        tsch_treeiter_t schema_collection;
        test( tsch_treeiter_enter_scope( &schema_collection, &schema_root ), LINE( "" ) );
        test( tsch_treeiter_next( &schema_collection ), LINE( "schema-only iteration failed" ) );
        test( schema_collection.row.name == 2, LINE( "schema-only child must start at its first row" ) );
        test( !tsch_treeiter_next( &schema_collection ), LINE( "schema-only iteration must return false after its last row" ) );
        test( schema_collection.idx == 0, LINE( "schema-only iteration must return false after its last row" ) );
        tsch_treeiter_reset( &schema_collection );
        test( tsch_treeiter_next( &schema_collection ), LINE( "reset schema-only iteration failed" ) );
        test( schema_collection.row.name == 2, LINE( "schema-only child reset must preserve its scope" ) );

        tsch_flater_init_input( &fl, &devinfo_schema, msg, NULL );
        test( fl.root == &fl, LINE( "root flaterator must point to itself" ) );
        test( fl.error_cb == tsch_flater_permissive_error_cb, LINE( "null callback must select the permissive policy" ) );

        test( tsch_flater_next( &fl ), LINE( "root iteration failed" ) );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        tag_x = tsch_flater_tag_x( &fl );
        test( (tag_x != NULL) && (strcmp( tag_x, "info" ) == 0), LINE( "flaterator root tag name failed" ) );

        test( !tsch_flater_next( &fl ), LINE( "root iteration must return false at TE" ) );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );

        printf( "   -- Testing reset \n" );

        tsch_flater_reset( &fl );
        test( tsch_flater_next( &fl ), LINE( "root iteration after reset failed" ) );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );

        printf( "   -- Testing scope entry and reset \n" );

        tsch_flater_t fc;
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        test( fc.root == fl.root, LINE( "child flaterator must retain the root pointer" ) );
        test( fc.error_cb == fl.error_cb, LINE( "child flaterator must retain the error callback" ) );
        test( tsch_flater_next( &fc ), LINE( "first child iteration failed" ) );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        tag_x = tsch_flater_tag_x( &fc );
        test( (tag_x != NULL) && (strcmp( tag_x, "msglen" ) == 0), LINE( "flaterator scalar tag name failed" ) );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( tsch_flater_next( &fc ), LINE( "second child iteration failed" ) );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_slice, LINE( "" ) );
        tag_x = tsch_flater_tag_x( &fc );
        test( (tag_x != NULL) && (strcmp( tag_x, "slice" ) == 0), LINE( "flaterator collection tag name failed" ) );
        test( !tsch_flater_next( &fc ), LINE( "child iteration must return false at TE" ) );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );
        test( !tsch_flater_next( &fc ), LINE( "repeated child iteration must remain false at TE" ) );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );
        tsch_flater_reset( &fc );
        test( tsch_flater_next( &fc ), LINE( "child iteration after reset failed" ) );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_msglen,
            LINE( "child reset must remain in the child scope" ) );
        test( !tsch_flater_enter_scope( &fc, &fc ), LINE( "primitive item is not a scope" ) );
        test( !tsch_flater_enter_scope( &fl, &fl ), LINE( "scope entry requires separate storage" ) );

        printf( "   -- Testing go_to \n" );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        tsch_flater_t initial_fc = fc;
        tsch_flater_t found;
        test(
            tsch_flater_tag_n(tsch_flater_go_to(&found, &fc, TSCH_NAM_DEVICE_INFO__info_slice)) == TSCH_NAM_DEVICE_INFO__info_slice,
            LINE( "" ) );
        test( found.root == fc.root, LINE( "navigation copy must retain the root pointer" ) );
        test( found.error_cb == fc.error_cb, LINE( "navigation copy must retain the error callback" ) );
        test( memcmp( &fc, &initial_fc, sizeof(fc) ) == 0, LINE( "initial position must remain unchanged" ) );
        test( tsch_flater_tag_n(tsch_flater_go_to(&found, &fc, TSCH_NAM_DEVICE_INFO__info_msglen)) ==
            TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        test( tsch_flater_go_to( &fc, &fc, TSCH_NAM_DEVICE_INFO__info_msglen ) == NULL,
            LINE( "go_to requires separate storage" ) );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        test( tsch_flater_go_to( &found, &fc, TSCH_NAM_DEVICE_INFO__info_msglen) != NULL, LINE( "" ) );
        test( tsch_flater_next( &found ) && (tsch_flater_tag_n( &found ) == TSCH_NAM_DEVICE_INFO__info_slice), LINE( "" ) );
        test(
            tsch_flater_tag_n( tsch_flater_go_to( &found, &fc,
                TSCH_NAM_DEVICE_INFO__info_slice,
                TSCH_NAM_DEVICE_INFO__info_slice_data)) == TSCH_NAM_DEVICE_INFO__info_slice_data,
            LINE( "" ) );

        printf( "   -- testing read with no argument \n" );

        TSCH_BLOB_NEW( stringblob, 100 );

        test( tsch_flater_read( &found, &stringblob ) && (stringblob.len == 11), LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );
        uint8_t short_read_buf[4] = { 1, 2, 3, 4 };
        tsch_blob_t short_read = { .buf = short_read_buf, .len = sizeof(short_read_buf) };
        test( !tsch_flater_read( &found, &short_read ), LINE( "undersized flaterator BLOB destination must fail" ) );
        test( (short_read.len == sizeof(short_read_buf)) && (short_read_buf[0] == 1) && (short_read_buf[3] == 4), LINE( "failed flaterator BLOB read must preserve destination" ) );

        uint8_t empty_blob_rows[] = { 0, 0, 16, 5, 0, 1, 1, 14, 0, 0 };
        uint8_t empty_blob_message_data[] = { 0x06, 0x00, 0x00 };
        tsch_schema_t empty_blob_schema = { .rows = { .buf = empty_blob_rows, .len = sizeof(empty_blob_rows) } };
        tsch_blob_t empty_blob_message = { .buf = empty_blob_message_data, .len = sizeof(empty_blob_message_data) };
        tsch_blob_t empty_blob_value = { .buf = NULL, .len = 0 };
        tsch_flater_t empty_blob_flat;
        test( tsch_flater_init_input( &empty_blob_flat, &empty_blob_schema, empty_blob_message, NULL ), LINE( "empty BLOB flaterator initialization failed" ) );
        test( tsch_flater_read( &empty_blob_flat, &empty_blob_value, 1 ) && (empty_blob_value.len == 0), LINE( "empty flaterator BLOB read must succeed" ) );

        printf( "   -- Testing read with name index argument \n" );
        uint32_t u32 = 0;
        test( tsch_flater_read( &fl, &u32, TSCH_NAM_DEVICE_INFO__info_msglen ), LINE( "" ) );
        test( u32 == 100, LINE( "" ) );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        u32 = 0;
        test( tsch_flater_read( &fc, &u32, TSCH_NAM_DEVICE_INFO__info_msglen ), LINE( "" ) );
        test( u32 == 100, LINE( "" ) );
        tsch_flater_t serial_flat;
        tsch_flater_go_to( &serial_flat, &fc, TSCH_NAM_DEVICE_INFO__info_slice );
        test( tsch_flater_read( &serial_flat, &u32, TSCH_NAM_DEVICE_INFO__info_slice_orig), LINE( "" ) );
        test( u32 == 0, LINE( "" ) );
        stringblob.buf[0] = 0;
        stringblob.len = sizeof(stringblob_buf);
        test( tsch_flater_read( &serial_flat, &stringblob, TSCH_NAM_DEVICE_INFO__info_slice_data ) && (stringblob.len == 11), LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );

        printf( "   -- Testing read with scoped name index argument \n" );
        uint8_t u8 = 4;
        test( tsch_flater_read( &fl, &u8, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_orig),
            LINE( "" ) );
        test( u8 == 0, LINE( "" ) );
        test( tsch_flater_read( &fl, &u8, TSCH_NAM_DEVICE_INFO__info_msglen ), LINE( "" ) );
        test( u8 == 100, LINE( "" ) );
        stringblob.buf[0] = 0;
        stringblob.len = sizeof(stringblob_buf);
        test( tsch_flater_read( &fl, &stringblob, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_data) && (stringblob.len == 11),
            LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );

        printf( "   -- Testing precise numeric conversions \n" );
        uint8_t numeric_rows[] = {
            0, 0, 16, 5, 0,      /* root VARIADIC */
            1, 1, 6, 0, 10,      /* UINT64 */
            2, 2, 10, 0, 15,     /* SINT64 */
            3, 3, 11, 0, 20,     /* FLOAT32 */
            4, 4, 2, 0, 0        /* BOOL */
        };
        tsch_schema_t numeric_schema = {
            .rows = { .buf = numeric_rows, .len = sizeof(numeric_rows) }
        };
        uint8_t numeric_storage[64];
        tsch_blob_t numeric_message = { .buf = numeric_storage, .len = sizeof(numeric_storage) };
        tsch_iter_t numeric_iter;
        tsch_flater_t numeric_flat;

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, UINT64_C(16777216) ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        float f32 = 0;
        test( tsch_flater_read( &numeric_flat, &f32 ) && (f32 == 16777216.0f),
            LINE( "exact UINT to float conversion failed" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, UINT64_C(16777217) ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        f32 = -1.0f;
        test( tsch_flater_read( &numeric_flat, &f32 ) && (f32 == 16777216.0f),
            LINE( "UINT rounding into float must be accepted" ) );
        double f64 = 0;
        test( tsch_flater_read( &numeric_flat, &f64 ) && (f64 == 16777217.0),
            LINE( "UINT that fits double exactly must be accepted" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, (UINT64_C(1) << 53) + 1 ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        f64 = -1;
        test( tsch_flater_read( &numeric_flat, &f64 ) && (f64 == (double)((UINT64_C(1) << 53) + 1)),
            LINE( "UINT rounding into double must be accepted" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, (UINT64_C(1) << 53) + 2 ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        test( tsch_flater_read( &numeric_flat, &f64 ) &&
            (f64 == (double)((UINT64_C(1) << 53) + 2)),
            LINE( "large UINT with sufficient trailing zero bits must fit double" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, 256 ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        uint8_t narrow_uint = 0xa5;
        test( tsch_flater_read( &numeric_flat, &narrow_uint ) && (narrow_uint == UINT8_MAX) && numeric_flat.has_errors,
            LINE( "permissive UINT narrowing must clamp and report" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_sint( &numeric_iter, 2, 255 ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        int8_t narrow_sint = 42;
        test( tsch_flater_read( &numeric_flat, &narrow_sint ) && (narrow_sint == INT8_MAX) && numeric_flat.has_errors,
            LINE( "permissive SINT narrowing must clamp and report" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        double fractional = 42.5;
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&fractional, sizeof(fractional) ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        uint64_t integer_result = 99;
        test( tsch_flater_read( &numeric_flat, &integer_result ) && (integer_result == 42),
            LINE( "FLOAT64 to UINT must discard the fractional part" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        float negative_fractional = -42.75f;
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&negative_fractional, sizeof(negative_fractional) ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        int64_t signed_result = 99;
        test( tsch_flater_read( &numeric_flat, &signed_result ) && (signed_result == -42),
            LINE( "FLOAT32 to SINT must discard the fractional part toward zero" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        double whole = 42.0;
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&whole, sizeof(whole) ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        uint8_t whole_result = 0;
        test( tsch_flater_read( &numeric_flat, &whole_result ) && (whole_result == 42),
            LINE( "exact float to integer conversion failed" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        double uint_overflow = 0x1p64;
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&uint_overflow, sizeof(uint_overflow) ),
            LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        integer_result = 99;
        test( tsch_flater_read( &numeric_flat, &integer_result ) && (integer_result == UINT64_MAX) && numeric_flat.has_errors,
            LINE( "permissive out-of-range float to UINT conversion must clamp and report" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        uint64_t nan_bits = UINT64_C(0x7ff8000000000000);
        double not_a_number;
        memcpy( &not_a_number, &nan_bits, sizeof(not_a_number) );
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&not_a_number, sizeof(not_a_number) ),
            LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        integer_result = 99;
        test( (!tsch_flater_read( &numeric_flat, &integer_result )) && (integer_result == 99),
            LINE( "NaN to integer conversion must fail without modifying output" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        test( tsch_iter_write_uint( &numeric_iter, 1, 2 ), LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        bool bool_result = true;
        test( tsch_flater_read( &numeric_flat, &bool_result ) && bool_result,
            LINE( "nonzero integer must convert to BOOL true" ) );

        test( tsch_iter_init_output( &numeric_iter, numeric_message ) == &numeric_iter, LINE( "numeric output initialization failed" ) );
        double imprecise_double = 0.1;
        test( tsch_iter_write_typX( &numeric_iter, 3, (uint8_t*)&imprecise_double, sizeof(imprecise_double) ),
            LINE( "" ) );
        test( tsch_flater_init_input( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        test( tsch_flater_next( &numeric_flat ), LINE( "numeric flaterator did not advance" ) );
        f32 = -1;
        test( tsch_flater_read( &numeric_flat, &f32 ) && (f32 != -1),
            LINE( "double to float with preserved integral part must be accepted" ) );

        test( tsch_flater_init_output( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        uint32_t exact_float_integer = UINT32_C(16777216);
        test( tsch_flater_write( &numeric_flat, 3, &exact_float_integer ),
            LINE( "integer fitting float32 must use the lean float32 representation" ) );
        tsch_iter_init_input( &numeric_iter, numeric_message );
        test( tsch_iter_next( &numeric_iter ) && numeric_iter.vlen == sizeof(float),
            LINE( "integer fitting float32 was not encoded as float32" ) );

        test( tsch_flater_init_output( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        uint32_t exact_double_integer = UINT32_C(16777217);
        test( tsch_flater_write( &numeric_flat, 3, &exact_double_integer ),
            LINE( "integer rounding into FLOAT32 must be accepted" ) );
        tsch_iter_init_input( &numeric_iter, numeric_message );
        test( tsch_iter_next( &numeric_iter ) && numeric_iter.vlen == sizeof(float),
            LINE( "FLOAT32 schema must encode four bytes" ) );

        test( tsch_flater_init_output( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        uint64_t inexact_float_integer = (UINT64_C(1) << 53) + 1;
        test( tsch_flater_write( &numeric_flat, 3, &inexact_float_integer ),
            LINE( "integer rounding into FLOAT32 must be accepted" ) );
        tsch_iter_init_input( &numeric_iter, numeric_message );
        test( tsch_iter_next( &numeric_iter ) && numeric_iter.vlen == sizeof(float),
            LINE( "rounded integer must append a FLOAT32 item" ) );

        test( tsch_flater_init_output( &numeric_flat, &numeric_schema, numeric_message, NULL ), LINE( "" ) );
        uint8_t oversized_value[8] = { 0 };
        bool tsch_flater_write_any(
            tsch_flater_t*, tsch_size_t, tsch_ntype_t, uint8_t*, tsch_size_t );
        test( !tsch_flater_write_any( &numeric_flat, 3, TSCH_FLOAT64, oversized_value, 260 ),
            LINE( "oversized numeric input length must not wrap" ) );
        tsch_iter_init_input( &numeric_iter, numeric_message );
        test( !tsch_iter_next( &numeric_iter ) && tsch_iter_is_end( &numeric_iter ),
            LINE( "oversized numeric input must not append an item" ) );

        printf( "   -- Testing of adding a structure at the end \n" );
        tsch_flater_reset( &fl );
        bool reset_write = TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            return true;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( !reset_write, LINE( "reset flaterator must be rejected for writing" ) );
        while( tsch_flater_next( &fl ) ) { }
        test( tsch_iter_is_end( &fl.iter ), LINE( "flaterator did not reach the message end" ) );
        uint8_t structure_buf[100] = { 0 };
        tsch_blob_t structure_msg = { .buf = structure_buf, .len = sizeof(structure_buf) };
        tsch_flater_t structure_flat;
        test( tsch_flater_init_output( &structure_flat, &devinfo_schema, structure_msg, NULL ), LINE( "structure output initialization failed" ) );
        bool ok = true;
        bool writer_received_temporary = false;
        ok = ok && TSCH_FLATER_WRITE_SCOPE( &structure_flat, TSCH_NAM_DEVICE_INFO__info )
        {
            writer_received_temporary = (sfl != &structure_flat);
            test( sfl->root == &structure_flat, LINE( "scope writer must retain the root output flaterator" ) );
            test( sfl->error_cb == structure_flat.error_cb, LINE( "scope writer must retain the error callback" ) );
            uint8_t mslen = 140;
            ok = ok && tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &mslen );
            ok = ok && TSCH_FLATER_WRITE_SCOPE( sfl, TSCH_NAM_DEVICE_INFO__info_slice )
            {
                uint8_t orig = 10;
                ok = ok && tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_slice_orig, &orig );
                ok = ok && tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_slice_data, "http://www.tauria.ee" );
                return ok;
            }
            TSCH_FLATER_CLOSE_SCOPE;
            char version[] = "after";
            ok = ok && tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_version, version );
            return ok;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( ok, LINE(""));
        test( writer_received_temporary, LINE( "scope writer must receive a temporary child flaterator" ) );
        test( (structure_flat.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &structure_flat.iter ), LINE( "successful scope write must advance to TE" ) );
        tsch_flater_t structure_input;
        test( tsch_flater_init_input( &structure_input, &devinfo_schema, structure_msg, NULL ), LINE( "structure input initialization failed" ) );
        test( tsch_flater_read(&structure_input, &u8, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_msglen), LINE(""));
        test( u8 == 140, LINE(""));
        test( tsch_flater_read(&structure_input, &u8, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_orig), LINE(""));
        test( u8 == 10, LINE(""));
        stringblob.len = sizeof(stringblob_buf);
        memset( stringblob.buf, 2, stringblob.len );
        test( tsch_flater_read(&structure_input, &stringblob, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_data) && (stringblob.len == 20), LINE(""));
        STRCOMP( stringblob.buf, "http://www.tauria.ee", LINE("") );
        test( stringblob.buf[20] == 0, LINE(""));
        memset( stringblob.buf, 2, stringblob.len );
        test( tsch_flater_read(&structure_input, &stringblob, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_version) && (stringblob.len == 5), LINE(""));
        STRCOMP( stringblob.buf, "after", LINE( "" ) );
        test( tsch_flater_next( &structure_input ) && (tsch_flater_tag_n( &structure_input ) == TSCH_NAM_DEVICE_INFO__info), LINE(""));

        printf( "   -- Testing manual flaterator scope writing \n" );
        uint8_t manual_buf[100] = { 0 };
        tsch_blob_t manual_msg = { .buf = manual_buf, .len = sizeof(manual_buf) };
        tsch_flater_t manual_root;
        tsch_flater_t manual_info;
        tsch_flater_t manual_slice;
        tsch_flater_t manual_variadic;
        tsch_flater_t manual_row;
        rewind_callback_count = 0;
        rewind_callback_reason = TSCH_FLATER_MALFORMED_ITEM;
        test( tsch_flater_init_output( &manual_root, &devinfo_schema, manual_msg, rewind_error_cb ), LINE( "manual output initialization failed" ) );
        test( tsch_flater_write_scope( &manual_info, &manual_root, TSCH_NAM_DEVICE_INFO__info ), LINE( "manual COLLECTION open failed" ) );
        test( (manual_root.iter.lc == 3) && (manual_root.tree.row.name == TSCH_NAM_DEVICE_INFO__info) && tsch_iter_is_end( &manual_info.iter ), LINE( "manual COLLECTION positions differ" ) );
        test( (manual_info.root == &manual_root) && (manual_info.error_cb == rewind_error_cb) && (manual_info.tree.scope_type == TSCH_COLLECTION), LINE( "manual child policy state differs" ) );

        tsch_flater_t rejected_scope = manual_root;
        tsch_flater_t rejected_scope_before = rejected_scope;
        tsch_flater_t manual_root_before = manual_root;
        test( !tsch_flater_write_scope( &rejected_scope, &manual_root, TSCH_NAM_DEVICE_INFO__info ), LINE( "parent positioned on TC must reject another open" ) );
        test( flater_state_is_equal( &rejected_scope, &rejected_scope_before ) && flater_state_is_equal( &manual_root, &manual_root_before ), LINE( "rejected non-end open changed flaterators" ) );

        uint64_t manual_msglen = 140;
        test( tsch_flater_write( &manual_info, TSCH_NAM_DEVICE_INFO__info_msglen, &manual_msglen ), LINE( "manual child primitive write failed" ) );
        test( (rewind_callback_count == 1) && (rewind_callback_reason == TSCH_FLATER_SOURCE_TYPE_WIDER) && manual_root.has_errors, LINE( "manual child did not propagate callback diagnostics to root" ) );

        rejected_scope_before = rejected_scope;
        tsch_flater_t manual_info_before = manual_info;
        test( !tsch_flater_write_scope( &rejected_scope, &manual_info, TSCH_NAM_DEVICE_INFO__info_msglen ), LINE( "primitive schema row must not open as a scope" ) );
        test( flater_state_is_equal( &rejected_scope, &rejected_scope_before ) && flater_state_is_equal( &manual_info, &manual_info_before ), LINE( "rejected primitive scope changed flaterators" ) );

        test( tsch_flater_write_scope( &manual_slice, &manual_info, TSCH_NAM_DEVICE_INFO__info_slice ), LINE( "manual nested COLLECTION open failed" ) );
        test( !tsch_flater_write_end( NULL, &manual_info ) && !tsch_flater_write_end( &manual_slice, NULL ) && !tsch_flater_write_end( &manual_slice, &manual_slice ), LINE( "manual close must reject invalid arguments" ) );
        tsch_flater_t reset_slice = manual_slice;
        (void)tsch_flater_reset( &reset_slice );
        tsch_flater_t reset_slice_before = reset_slice;
        manual_info_before = manual_info;
        test( !tsch_flater_write_end( &reset_slice, &manual_info ), LINE( "reset child must not close" ) );
        test( flater_state_is_equal( &reset_slice, &reset_slice_before ) && flater_state_is_equal( &manual_info, &manual_info_before ), LINE( "failed close changed flaterators" ) );
        tsch_flater_t wrong_child_before = manual_slice;
        manual_root_before = manual_root;
        test( !tsch_flater_write_end( &manual_slice, &manual_root ), LINE( "scope must close only through its retained parent" ) );
        test( flater_state_is_equal( &manual_slice, &wrong_child_before ) && flater_state_is_equal( &manual_root, &manual_root_before ), LINE( "wrong-parent close changed flaterators" ) );
        uint32_t manual_orig = 10;
        test( tsch_flater_write( &manual_slice, TSCH_NAM_DEVICE_INFO__info_slice_orig, &manual_orig ), LINE( "manual nested primitive write failed" ) );
        test( tsch_flater_write_end( &manual_slice, &manual_info ) && !tsch_iter_is_ok( &manual_slice.iter ) && tsch_iter_is_end( &manual_info.iter ), LINE( "manual nested COLLECTION close failed" ) );
        char manual_version[] = "after";
        test( tsch_flater_write( &manual_info, TSCH_NAM_DEVICE_INFO__info_version, manual_version ), LINE( "parent write after manual close failed" ) );

        test( tsch_flater_write_scope( &manual_variadic, &manual_info, TSCH_NAM_DEVICE_INFO__info_schbin ), LINE( "manual VARIADIC open failed" ) );
        test( manual_variadic.tree.scope_type == TSCH_VARIADIC, LINE( "manual VARIADIC schema state differs" ) );
        test( tsch_flater_write_scope( &manual_row, &manual_variadic, TSCH_NAM_DEVICE_INFO__info_schbin_schrow ), LINE( "manual COLLECTION inside VARIADIC open failed" ) );
        uint16_t manual_idx = 7;
        test( tsch_flater_write( &manual_row, TSCH_NAM_DEVICE_INFO__info_schbin_schrow_idx, &manual_idx ), LINE( "manual VARIADIC row write failed" ) );
        test( tsch_flater_write_end( &manual_row, &manual_variadic ) && tsch_flater_write_end( &manual_variadic, &manual_info ) && tsch_flater_write_end( &manual_info, &manual_root ), LINE( "manual nested close chain failed" ) );
        test( !tsch_iter_is_ok( &manual_info.iter ) && (manual_root.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &manual_root.iter ), LINE( "manual root did not return to output TE" ) );

        tsch_flater_t manual_input;
        test( tsch_flater_init_input( &manual_input, &devinfo_schema, manual_msg, NULL ), LINE( "manual message input initialization failed" ) );
        uint32_t decoded_manual = 0;
        test( tsch_flater_read( &manual_input, &decoded_manual, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_msglen ) && (decoded_manual == 140), LINE( "manual message length differs" ) );
        decoded_manual = 0;
        test( tsch_flater_read( &manual_input, &decoded_manual, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_orig ) && (decoded_manual == 10), LINE( "manual nested value differs" ) );
        uint16_t decoded_idx = 0;
        test( tsch_flater_read( &manual_input, &decoded_idx, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_schbin, TSCH_NAM_DEVICE_INFO__info_schbin_schrow, TSCH_NAM_DEVICE_INFO__info_schbin_schrow_idx ) && (decoded_idx == 7), LINE( "manual VARIADIC value differs" ) );

        uint8_t manual_failure_buf[16];
        memset( manual_failure_buf, 0xa5, sizeof(manual_failure_buf) );
        tsch_blob_t manual_failure_msg = { .buf = manual_failure_buf, .len = sizeof(manual_failure_buf) };
        tsch_flater_t manual_failure_parent;
        tsch_flater_t manual_failure_child;
        test( tsch_flater_init_output( &manual_failure_parent, &devinfo_schema, manual_failure_msg, NULL ), LINE( "manual failure output initialization failed" ) );
        memset( &manual_failure_child, 0x5a, sizeof(manual_failure_child) );
        tsch_flater_t manual_failure_parent_before = manual_failure_parent;
        tsch_flater_t manual_failure_child_before = manual_failure_child;
        uint8_t manual_failure_bytes[sizeof(manual_failure_buf)];
        memcpy( manual_failure_bytes, manual_failure_buf, sizeof(manual_failure_bytes) );
        test( !tsch_flater_write_scope( NULL, &manual_failure_parent, TSCH_NAM_DEVICE_INFO__info ) && !tsch_flater_write_scope( &manual_failure_child, NULL, TSCH_NAM_DEVICE_INFO__info ) && !tsch_flater_write_scope( &manual_failure_parent, &manual_failure_parent, TSCH_NAM_DEVICE_INFO__info ), LINE( "manual open must reject invalid arguments" ) );
        test( !tsch_flater_write_scope( &manual_failure_child, &manual_failure_parent, TSCH_NOTHING ), LINE( "manual open must reject a missing schema name" ) );
        test( flater_state_is_equal( &manual_failure_parent, &manual_failure_parent_before ) && flater_state_is_equal( &manual_failure_child, &manual_failure_child_before ) && (memcmp( manual_failure_buf, manual_failure_bytes, sizeof(manual_failure_buf) ) == 0), LINE( "failed manual open changed state or message" ) );
        (void)tsch_flater_reset( &manual_failure_parent );
        manual_failure_parent_before = manual_failure_parent;
        test( !tsch_flater_write_scope( &manual_failure_child, &manual_failure_parent, TSCH_NAM_DEVICE_INFO__info ) && flater_state_is_equal( &manual_failure_parent, &manual_failure_parent_before ), LINE( "reset parent must reject manual open" ) );

        uint8_t manual_short_buf[2] = { 0xa5, 0xa5 };
        tsch_blob_t manual_short_msg = { .buf = manual_short_buf, .len = sizeof(manual_short_buf) };
        tsch_flater_t manual_short_parent;
        tsch_flater_t manual_short_child;
        test( tsch_flater_init_output( &manual_short_parent, &devinfo_schema, manual_short_msg, NULL ), LINE( "manual short output initialization failed" ) );
        memset( &manual_short_child, 0x5a, sizeof(manual_short_child) );
        tsch_flater_t manual_short_parent_before = manual_short_parent;
        tsch_flater_t manual_short_child_before = manual_short_child;
        uint8_t manual_short_before[sizeof(manual_short_buf)];
        memcpy( manual_short_before, manual_short_buf, sizeof(manual_short_before) );
        test( !tsch_flater_write_scope( &manual_short_child, &manual_short_parent, TSCH_NAM_DEVICE_INFO__info ), LINE( "manual scope without parent TE capacity must fail" ) );
        test( flater_state_is_equal( &manual_short_parent, &manual_short_parent_before ) && flater_state_is_equal( &manual_short_child, &manual_short_child_before ) && (memcmp( manual_short_buf, manual_short_before, sizeof(manual_short_buf) ) == 0), LINE( "short manual open changed state or message" ) );
        uint8_t invalid_argument_buf[16] = { 0 };
        tsch_blob_t invalid_argument_msg = { .buf = invalid_argument_buf, .len = sizeof(invalid_argument_buf) };
        tsch_flater_t invalid_argument_flat;
        test( tsch_flater_init_output( &invalid_argument_flat, &devinfo_schema, invalid_argument_msg, NULL ), LINE( "" ) );
        tsch_flater_t invalid_argument_before = invalid_argument_flat;
        test( !tsch_flater_scope_creator( NULL, TSCH_NAM_DEVICE_INFO__info, accept_empty_scope ), LINE( "null flaterator must be rejected" ) );
        test( !tsch_flater_scope_creator( &invalid_argument_flat, TSCH_NAM_DEVICE_INFO__info, NULL ), LINE( "null scope writer must be rejected" ) );
        test( flater_state_is_equal( &invalid_argument_flat, &invalid_argument_before ), LINE( "rejected scope writer must preserve the flaterator" ) );
        test( invalid_argument_buf[0] == 0, LINE( "rejected scope writer must preserve the message" ) );
        test( tsch_flater_scope_creator( &invalid_argument_flat, TSCH_NAM_DEVICE_INFO__info, accept_empty_scope ), LINE( "empty scope writing failed" ) );
        test( (invalid_argument_flat.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &invalid_argument_flat.iter ), LINE( "empty scope write must advance to TE" ) );
        test( (invalid_argument_buf[0] == 3) && (invalid_argument_buf[1] == 0) && (invalid_argument_buf[2] == 0), LINE( "empty scope encoding differs" ) );

        uint8_t exact_scope_buf[3] = { 0xa5, 0xa5, 0xa5 };
        tsch_blob_t exact_scope_msg = { .buf = exact_scope_buf, .len = sizeof(exact_scope_buf) };
        tsch_flater_t exact_scope_flat;
        test( tsch_flater_init_output( &exact_scope_flat, &devinfo_schema, exact_scope_msg, NULL ), LINE( "exact flaterator scope initialization failed" ) );
        bool exact_scope_written = TSCH_FLATER_WRITE_SCOPE( &exact_scope_flat, TSCH_NAM_DEVICE_INFO__info )
        {
            test( sfl->iter.blob.len == 1, LINE( "flaterator child must exclude its parent TE" ) );
            return true;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( exact_scope_written && (memcmp( exact_scope_buf, "\x03\x00\x00", sizeof(exact_scope_buf) ) == 0), LINE( "exact flaterator scope write failed" ) );

        uint8_t insufficient_scope_buf[2] = { 0xa5, 0xa5 };
        tsch_blob_t insufficient_scope_msg = { .buf = insufficient_scope_buf, .len = sizeof(insufficient_scope_buf) };
        tsch_flater_t insufficient_scope_flat;
        test( tsch_flater_init_output( &insufficient_scope_flat, &devinfo_schema, insufficient_scope_msg, NULL ), LINE( "short flaterator scope initialization failed" ) );
        tsch_flater_t insufficient_scope_before = insufficient_scope_flat;
        bool insufficient_writer_called = false;
        bool insufficient_scope_written = TSCH_FLATER_WRITE_SCOPE( &insufficient_scope_flat, TSCH_NAM_DEVICE_INFO__info )
        {
            insufficient_writer_called = true;
            return true;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( !insufficient_scope_written && !insufficient_writer_called, LINE( "scope without parent-TE capacity must fail before its writer" ) );
        test( flater_state_is_equal( &insufficient_scope_flat, &insufficient_scope_before ) && (insufficient_scope_buf[0] == 0) && (insufficient_scope_buf[1] == 0xa5),
            LINE( "failed short scope write must roll back flaterator and message" ) );

        invalid_argument_flat.iter.blob.buf = NULL;
        invalid_argument_before = invalid_argument_flat;
        test( !tsch_flater_scope_creator( &invalid_argument_flat, TSCH_NAM_DEVICE_INFO__info, accept_empty_scope ), LINE( "null output buffer must be rejected" ) );
        test( flater_state_is_equal( &invalid_argument_flat, &invalid_argument_before ), LINE( "rejected output buffer must preserve the flaterator" ) );

        uint8_t before_rollback[sizeof(buf)];
        memcpy( before_rollback, buf, sizeof(buf) );
        tsch_flater_t before_rollback_flat = fl;
        tsch_iter_t before_end = TSCH_ITER_INIT( msg );
        while( tsch_iter_next( &before_end ) ) { }
        tsch_size_t before_used = before_end.idx + 1;
        bool rolled_back = TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            uint8_t discarded = 1;
            (void)tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &discarded );
            return false;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( !rolled_back, LINE("failed scope callback must report rollback") );
        test( flater_state_is_equal( &fl, &before_rollback_flat ), LINE( "scope rollback must preserve the supplied flaterator" ) );
        test( memcmp( before_rollback, buf, before_used ) == 0, LINE("scope rollback must restore the message") );

        uint8_t continuation_buf[64] = { 0 };
        tsch_blob_t continuation_msg = { .buf = continuation_buf, .len = sizeof(continuation_buf) };
        tsch_flater_t continuation_flat;
        test( tsch_flater_init_output( &continuation_flat, &devinfo_schema, continuation_msg, NULL ), LINE( "" ) );
        bool continued = TSCH_FLATER_WRITE_SCOPE( &continuation_flat, TSCH_NAM_DEVICE_INFO__info )
        {
            bool nested_rolled_back = TSCH_FLATER_WRITE_SCOPE( sfl, TSCH_NAM_DEVICE_INFO__info_slice )
            {
                uint8_t discarded = 55;
                (void)tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_slice_orig, &discarded );
                return false;
            }
            TSCH_FLATER_CLOSE_SCOPE;
            char version[] = "after";
            return (!nested_rolled_back) && tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_version, version );
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( continued, LINE( "parent scope must continue after nested rollback" ) );
        test( (continuation_flat.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &continuation_flat.iter ), LINE( "continued scope write must advance to TE" ) );
        uint8_t continuation_text[8] = { 0 };
        tsch_blob_t continuation_value = { .buf = continuation_text, .len = sizeof(continuation_text) };
        tsch_flater_t continuation_input;
        test( tsch_flater_init_input( &continuation_input, &devinfo_schema, continuation_msg, NULL ), LINE( "continued message input initialization failed" ) );
        test( tsch_flater_read( &continuation_input, &continuation_value, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_version ) && (continuation_value.len == 5), LINE( "item written after nested rollback is missing" ) );
        STRCOMP( continuation_text, "after", LINE( "" ) );
        u8 = 99;
        test( !tsch_flater_read( &continuation_input, &u8, TSCH_NAM_DEVICE_INFO__info, TSCH_NAM_DEVICE_INFO__info_slice, TSCH_NAM_DEVICE_INFO__info_slice_orig ), LINE( "rolled-back nested item must be absent" ) );
        test( u8 == 99, LINE( "missing rolled-back item must not modify its destination" ) );

        bool duplicate_written = TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            uint8_t first = 1;
            uint8_t second = 2;
            bool wrote_first = tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &first );
            bool wrote_second = tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &second );
            test( wrote_first > 0, LINE( "duplicate test first write failed" ) );
            test( wrote_second > 0, LINE( "duplicate test second write failed" ) );
            return wrote_first > 0 && wrote_second > 0;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( duplicate_written, LINE( "scope writing must defer COLLECTION duplicate checking" ) );
    }

    printf( " flater done \n\n");
    return true;
}
