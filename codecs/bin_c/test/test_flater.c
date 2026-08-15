#include "testmain.h"
#include "../src/tschema_check.h"
#include "tschema_device_info_schema.h"

bool test_flater( void )
{
    uint8_t buf[100];   // the message to flaterate
    tsch_blob_t msg = { .buf = buf, .len = sizeof(buf) };
    char errorbuf[500];   // temporary error message

    {
        printf( "\n### Producing message for flaterator to iterate \n\n" );

        tsch_format_buf( &msg );
        tsch_iter_t iter_ini = TSCH_ITER_INIT(msg);
        tsch_iter_t iter = iter_ini;
        tsch_iter_t info;
        tsch_iter_t slice;
        uint32_t u32;

        test( tsch_iter_write_scope( &iter, 0 ), LINE( "" ) );
        test( tsch_iter_enter_scope( &info, &iter ), LINE( "" ) );
        u32 = 100;
        test( tsch_iter_write( &info, 1, &u32 ), LINE("") );
        test( tsch_iter_is_end( &info ), LINE( "" ) );
        test( tsch_iter_write_scope( &info, 4 ), LINE( "" ) );
        test( tsch_iter_enter_scope( &slice, &info ), LINE( "" ) );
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
            "03,05,64,13,09,00,06,0b,74,68,69,73,69,73,61,62,6c,6f,62,00,00,00",
            LINE("") );
    }

    {
        printf( "\n### Flaterator tests.\n\n" );

        printf( "   -- Running the method next \n" );
        tsch_schema_t devinfo_schema;
        tsch_flater_t fl;

        tsch_schema_init( &devinfo_schema, tschema_device_info_flatrows );

        printf( "   -- Testing schema name binary search \n" );
        test( tsch_schema_name_n( &devinfo_schema, "data" ) == TSCH_NAM_DEVICE_INFO__info_slice_data, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "info" ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( tsch_schema_name_n( &devinfo_schema, "schrow" ) == TSCH_NAM_DEVICE_INFO__info_schrow, LINE( "" ) );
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
        test( tsch_flater_init( &unknown_flat, &devinfo_schema, unknown_message ), LINE( "" ) );
        tsch_flater_next( &unknown_flat );
#if TSCH_FLATER_PERMISSIVE
        test( unknown_flat.idx != 0 && tsch_flater_tag_n( &unknown_flat ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( unknown_flat.iter.tag == 0 && unknown_flat.iter.lc == 3, LINE( "" ) );
#else
        test( unknown_flat.idx == 0, LINE( "strict mode must stop on an unknown item" ) );
        test( unknown_flat.iter.tag == 63 && unknown_flat.iter.lc == 0, LINE( "strict mode stopped at the wrong item" ) );
#endif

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
        test( tsch_flater_init( &duplicate_flat, &devinfo_schema, duplicate_message ), LINE( "" ) );
        tsch_flater_next( &duplicate_flat );
        test( tsch_flater_tag_n( &duplicate_flat ) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        tsch_flater_t duplicate_info;
        test( tsch_flater_enter_scope( &duplicate_info, &duplicate_flat ), LINE( "" ) );
        tsch_flater_next( &duplicate_info );
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        tsch_flater_next( &duplicate_info );
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_name, LINE( "" ) );
        tsch_flater_next( &duplicate_info );
#if TSCH_FLATER_PERMISSIVE
        test( tsch_flater_tag_n( &duplicate_info ) == TSCH_NAM_DEVICE_INFO__info_msglen,
            LINE( "permissive mode may accept duplicate COLLECTION tags" ) );
#else
        test( duplicate_info.idx == 0, LINE( "strict mode must reject a duplicate COLLECTION tag" ) );
        test( duplicate_info.iter.tag == 1, LINE( "strict mode stopped at the wrong duplicate" ) );
#endif

        printf( "   -- Testing repeated VARIADIC tags \n" );
        uint8_t variadic_rows[] = {
            0, 0, 0, 5, 0,
            0, 1, 8, 10, 0,
            9, 2, 9, 15, 0,
            1, 3, 8, 0, 0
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
        test( tsch_flater_init( &variadic_flat, &variadic_schema, variadic_message ), LINE( "" ) );
        tsch_flater_next( &variadic_flat );
        test( tsch_flater_tag_n( &variadic_flat ) == 1, LINE( "" ) );
        tsch_flater_t info_flat;
        test( tsch_flater_enter_scope( &info_flat, &variadic_flat ), LINE( "" ) );
        tsch_flater_next( &info_flat );
        test( tsch_flater_tag_n( &info_flat ) == 2, LINE( "" ) );
        tsch_flater_t schbin_flat;
        test( tsch_flater_enter_scope( &schbin_flat, &info_flat ), LINE( "" ) );
        tsch_flater_next( &schbin_flat );
        test( tsch_flater_tag_n( &schbin_flat ) == 3, LINE( "" ) );
        tsch_flater_next( &schbin_flat );
        test( tsch_flater_tag_n( &schbin_flat ) == 3,
            LINE( "VARIADIC must accept repeated tags" ) );

        tsch_flater_t schema_root;
        test( tsch_flater_init( &schema_root, &variadic_schema, variadic_message ), LINE( "" ) );
        schema_root.iter.blob.buf = NULL;
        tsch_flater_t schema_item;
        tsch_flater_go_to( &schema_item, &schema_root, 1 );
        tsch_flater_t schema_collection;
        test( tsch_flater_enter_scope( &schema_collection, &schema_item ), LINE( "" ) );
        tsch_flater_next( &schema_collection );
        test( tsch_flater_tag_n( &schema_collection ) == 2,
            LINE( "schema-only child must start at its first row" ) );
        tsch_flater_reset( &schema_collection );
        tsch_flater_next( &schema_collection );
        test( tsch_flater_tag_n( &schema_collection ) == 2,
            LINE( "schema-only child reset must preserve its scope" ) );

        tsch_flater_init( &fl, &devinfo_schema, msg );

        tsch_flater_next( &fl );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );

        tsch_flater_next( &fl );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );

        printf( "   -- Testing reset \n" );

        tsch_flater_reset( &fl );
        tsch_flater_next( &fl );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );

        printf( "   -- Testing scope entry and reset \n" );

        tsch_flater_t fc;
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        tsch_flater_next( &fc );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        tsch_flater_next( &fc );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_serial, LINE( "" ) );
        tsch_flater_next( &fc );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );
        tsch_flater_next( &fc );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO_, LINE( "" ) );
        tsch_flater_reset( &fc );
        tsch_flater_next( &fc );
        test( tsch_flater_tag_n(&fc) == TSCH_NAM_DEVICE_INFO__info_msglen,
            LINE( "child reset must remain in the child scope" ) );
        test( !tsch_flater_enter_scope( &fc, &fc ), LINE( "primitive item is not a scope" ) );
        test( !tsch_flater_enter_scope( &fl, &fl ), LINE( "scope entry requires separate storage" ) );

        printf( "   -- Testing go_to \n" );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        tsch_flater_t initial_fc = fc;
        tsch_flater_t found;
        test(
            tsch_flater_tag_n(tsch_flater_go_to(&found, &fc, TSCH_NAM_DEVICE_INFO__info_serial)) == TSCH_NAM_DEVICE_INFO__info_serial,
            LINE( "" ) );
        test( memcmp( &fc, &initial_fc, sizeof(fc) ) == 0, LINE( "initial position must remain unchanged" ) );
        test( tsch_flater_tag_n(tsch_flater_go_to(&found, &fc, TSCH_NAM_DEVICE_INFO__info_msglen)) ==
            TSCH_NAM_DEVICE_INFO__info_msglen, LINE( "" ) );
        test( tsch_flater_go_to( &fc, &fc, TSCH_NAM_DEVICE_INFO__info_msglen ) == NULL,
            LINE( "go_to requires separate storage" ) );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        test( tsch_flater_tag_n(
            tsch_flater_next( tsch_flater_go_to( &found, &fc, TSCH_NAM_DEVICE_INFO__info_msglen))
        ) == TSCH_NAM_DEVICE_INFO__info_serial, LINE( "" ) );
        test(
            tsch_flater_tag_n( tsch_flater_go_to( &found, &fc,
                TSCH_NAM_DEVICE_INFO__info_serial,
                TSCH_NAM_DEVICE_INFO__info_slice_data)) == TSCH_NAM_DEVICE_INFO__info_slice_data,
            LINE( "" ) );

        printf( "   -- testing read with no argument \n" );

        TSCH_BLOB_NEW( stringblob, 100 );

        test( tsch_flater_read( &found, &stringblob ) == 11, LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );

        printf( "   -- Testing read with name index argument \n" );
        uint32_t u32 = 0;
        test( tsch_flater_read( &fl, &u32, TSCH_NAM_DEVICE_INFO__info_msglen ) == 4, LINE( "" ) );
        test( u32 == 100, LINE( "" ) );
        test( tsch_flater_enter_scope( &fc, &fl ), LINE( "" ) );
        u32 = 0;
        test( tsch_flater_read( &fc, &u32, TSCH_NAM_DEVICE_INFO__info_msglen ) == 4, LINE( "" ) );
        test( u32 == 100, LINE( "" ) );
        tsch_flater_t serial_flat;
        tsch_flater_go_to( &serial_flat, &fc, TSCH_NAM_DEVICE_INFO__info_serial );
        test( tsch_flater_read( &serial_flat, &u32, TSCH_NAM_DEVICE_INFO__info_slice_orig) == 4, LINE( "" ) );
        test( u32 == 0, LINE( "" ) );
        stringblob.buf[0] = 0;
        test( tsch_flater_read( &serial_flat, &stringblob, TSCH_NAM_DEVICE_INFO__info_slice_data ) == 11, LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );

        printf( "   -- Testing read with scoped name index argument \n" );
        uint8_t u8 = 4;
        test( tsch_flater_read( &fl, &u8, TSCH_NAM_DEVICE_INFO__info_serial, TSCH_NAM_DEVICE_INFO__info_slice_orig) == 1,
            LINE( "" ) );
        test( u8 == 0, LINE( "" ) );
        test( tsch_flater_read( &fl, &u8, TSCH_NAM_DEVICE_INFO__info_msglen ) == 1, LINE( "" ) );
        test( u8 == 100, LINE( "" ) );
        stringblob.buf[0] = 0;
        test( tsch_flater_read( &fl, &stringblob, TSCH_NAM_DEVICE_INFO__info_serial, TSCH_NAM_DEVICE_INFO__info_slice_data) == 11,
            LINE( "" ) );
        STRCOMP( stringblob.buf, "thisisablob", LINE("") );

        printf( "   -- Testing of adding a structure at the end \n" );
        tsch_flater_reset( &fl );
        bool ok = true;
        ok = ok && TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            uint8_t mslen = 140;
            ok = ok && (tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &mslen ) > 0);
            ok = ok && TSCH_FLATER_WRITE_SCOPE( sfl, TSCH_NAM_DEVICE_INFO__info_schurl )
            {
                uint8_t orig = 10;
                ok = ok && (tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_slice_orig, &orig ) > 0);
                ok = ok && (tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_slice_data, "http://www.tauria.ee" ) > 0);
                return ok;
            }
            TSCH_FLATER_CLOSE_SCOPE;
            return ok;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( ok, LINE(""));
        test( tsch_flater_tag_n(&fl) == TSCH_NAM_DEVICE_INFO__info, LINE( "" ) );
        test( tsch_flater_read(&fl, &u8, TSCH_NAM_DEVICE_INFO__info_msglen) == 1, LINE(""));
        test( u8 == 140, LINE(""));
        test( tsch_flater_read(&fl, &u8, TSCH_NAM_DEVICE_INFO__info_schurl, TSCH_NAM_DEVICE_INFO__info_slice_orig) == 1, LINE(""));
        test( u8 == 10, LINE(""));
        memset( stringblob.buf, 2, stringblob.len );
        test( tsch_flater_read(&fl, &stringblob, TSCH_NAM_DEVICE_INFO__info_schurl, TSCH_NAM_DEVICE_INFO__info_slice_data) == 20, LINE(""));
        STRCOMP( stringblob.buf, "http://www.tauria.ee", LINE("") );
        test( stringblob.buf[20] == 0, LINE(""));
        test( tsch_flater_tag_n( tsch_flater_next( &fl )) == TSCH_NAM_DEVICE_INFO_, LINE(""));

        uint8_t before_rollback[sizeof(buf)];
        memcpy( before_rollback, buf, sizeof(buf) );
        tsch_iter_t before_end = TSCH_ITER_INIT( msg );
        while( tsch_iter_next( &before_end ) ) { }
        tsch_size_t before_used = before_end.idx + 1;
        tsch_flater_reset( &fl );
        bool rolled_back = TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            uint8_t discarded = 1;
            (void)tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &discarded );
            return false;
        }
        TSCH_FLATER_CLOSE_SCOPE;
        test( !rolled_back, LINE("failed scope callback must report rollback") );
        test( memcmp( before_rollback, buf, before_used ) == 0, LINE("scope rollback must restore the message") );

        memcpy( before_rollback, buf, sizeof(buf) );
        before_end = (tsch_iter_t)TSCH_ITER_INIT( msg );
        while( tsch_iter_next( &before_end ) ) { }
        before_used = before_end.idx + 1;
        tsch_flater_reset( &fl );
        bool duplicate_written = TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO__info )
        {
            uint8_t first = 1;
            uint8_t second = 2;
            tsch_size_t wrote_first = tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &first );
            tsch_size_t wrote_second = tsch_flater_write( sfl, TSCH_NAM_DEVICE_INFO__info_msglen, &second );
            test( wrote_first > 0, LINE( "duplicate test first write failed" ) );
            test( wrote_second > 0, LINE( "duplicate test second write failed" ) );
            return wrote_first > 0 && wrote_second > 0;
        }
        TSCH_FLATER_CLOSE_SCOPE;
#if TSCH_FLATER_PERMISSIVE
        test( duplicate_written, LINE( "permissive mode must not scan COLLECTION duplicates" ) );
#else
        test( !duplicate_written, LINE( "strict mode must reject written COLLECTION duplicates" ) );
        test( memcmp( before_rollback, buf, before_used ) == 0,
            LINE( "duplicate COLLECTION rollback must restore the message" ) );
#endif
    }

    printf( " flater done \n\n");
    return true;
}
