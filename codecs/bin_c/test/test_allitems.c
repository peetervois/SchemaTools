#include "testmain.h"
#include "tschema_check.h"
#include "tschema_allitems_schema.h"
#include <float.h>
#include <math.h>

static bool write_sint_float_variadic( tsch_flater_t *flat )
{
    int32_t float32_input = -12345;
    int64_t float64_input = -INT64_C( 1234567890123456 );
    bool ok = (flat != NULL);

    if( ok ) { ok = tsch_flater_write( flat, TSCH_NAM_ALLITEMS__test_variadic_a_float32, &float32_input ) > 0; }
    if( ok ) { ok = tsch_flater_write( flat, TSCH_NAM_ALLITEMS__test_variadic_a_float64, &float64_input ) > 0; }
    return ok;
}

bool test_allitems( void )
{
    char errorbuf[200];
    static uint8_t reference[] = {
        0xa0, 0x1f, 0xa5, 0x1f, 0x00, 0xa9, 0x1f, 0x87, 0x8e, 0x02, 0xad, 0x1f, 0xf9, 0xf1, 0x7d,
        0xb2, 0x1f, 0x04, 0x1f, 0x85, 0x45, 0x41, 0xbe, 0x1f, 0x08, 0x7a, 0x70, 0x2f, 0xd3, 0xfc, 0xb0,
        0x28, 0x40, 0xb6, 0x1f, 0x10, 0x61, 0x62, 0x63, 0x64, 0xc3, 0xb6, 0xc3, 0xa4, 0xc3, 0xb5, 0xc3,
        0xbc, 0xc3, 0xb8, 0xc3, 0xa5, 0xba, 0x1f, 0x0f, 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56,
        0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90, 0xa0, 0x1f, 0x00
    };
    uint8_t output_storage[128];
    uint8_t blob_bytes[] = { 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90 };
    uint8_t scoped_bytes[] = { 0x2b, 0xa0, 0x1f, 0xa5, 0x1f, 0x00, 0xad, 0x1f, 0xb8, 0x7c, 0x00, 0xc3, 0x02, 0xa0, 0x1f, 0xa0, 0x1f, 0xa0, 0x1f, 0x00, 0x00 };
    char utf8[] = "abcdöäõüøå";
    tsch_blob_t reference_message = { .buf = reference, .len = sizeof(reference) };
    tsch_blob_t output_message = { .buf = output_storage, .len = sizeof(output_storage) };
    tsch_blob_t blob = { .buf = blob_bytes, .len = sizeof(blob_bytes) };
    tsch_blob_t scoped_message = { .buf = scoped_bytes, .len = sizeof(scoped_bytes) };
    tsch_schema_t schema;
    tsch_flater_t flat;
    tsch_iter_t iter;
    bool flag = true;
    bool boolean = false;
    uint16_t uint_value = 34567;
    int32_t sint_value = -34567;
    float float32_value = 12.345f;
    double float64_value = 12.345678901234567;
    bool ok = tsch_schema_init( &schema, tschema_allitems_flatrows );

    printf( "   -- Testing allitems reference message\n" );
    tsch_blob_t empty_output = { 0 };
    test( !tsch_flater_init_output( &flat, &schema, empty_output ), LINE( "empty flaterator output storage must fail initialization" ) );
    tsch_iter_init_input( &iter, reference_message );
    test( tsch_iter_next( &iter ) && (iter.tag == 1000) && (iter.lc == 0), LINE( "iterator flag item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1001) && (iter.lc == 1), LINE( "iterator bool item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1002) && (iter.lc == 1), LINE( "iterator uint item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1003) && (iter.lc == 1), LINE( "iterator sint item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1004) && (iter.vlen == sizeof(float)), LINE( "iterator FLOAT32 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1007) && (iter.vlen == sizeof(double)), LINE( "iterator FLOAT64 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1005) && (iter.vlen == 16), LINE( "iterator UTF8 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1006) && (iter.vlen == sizeof(blob_bytes)), LINE( "iterator BLOB item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1000) && (iter.lc == 0) && !tsch_iter_next( &iter ) && tsch_iter_is_end( &iter ), LINE( "iterator root TE failed" ) );
    if( ok ) { ok = tsch_flater_init_input( &flat, &schema, reference_message ); }
    test( ok, LINE( "allitems schema initialization failed" ) );
    test( tsch_flater_read( &flat, &flag, TSCH_NAM_ALLITEMS__test_flag ) == sizeof(flag) && flag, LINE( "flag decode failed" ) );
    test( tsch_flater_read( &flat, &boolean, TSCH_NAM_ALLITEMS__test_bool ) == sizeof(boolean) && !boolean, LINE( "bool decode failed" ) );
    test( tsch_flater_read( &flat, &uint_value, TSCH_NAM_ALLITEMS__test_uint ) == sizeof(uint_value) && uint_value == 34567, LINE( "uint decode failed" ) );
    test( tsch_flater_read( &flat, &sint_value, TSCH_NAM_ALLITEMS__test_sint ) == sizeof(sint_value) && sint_value == -34567, LINE( "sint decode failed" ) );
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 ) == sizeof(float32_value) && fabsf( float32_value - 12.345f ) <= 0.0005f, LINE( "FLOAT32 decode failed" ) );
    test( tsch_flater_read( &flat, &float64_value, TSCH_NAM_ALLITEMS__test_float64 ) == sizeof(float64_value) && float64_value == 12.345678901234567, LINE( "FLOAT64 decode failed" ) );

    printf( "   -- Testing scoped tags reused from root\n" );
    test( tsch_flater_init_input( &flat, &schema, scoped_message ), LINE( "scoped reference initialization failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_collection), LINE( "collection item failed" ) );
    tsch_flater_t collection;
    test( tsch_flater_enter_scope( &collection, &flat ), LINE( "collection scope entry failed" ) );
    test( tsch_flater_read( &collection, &flag, TSCH_NAM_ALLITEMS__test_collection_a_flag ) == sizeof(flag) && flag, LINE( "collection reused FLAG tag failed" ) );
    test( tsch_flater_read( &collection, &boolean, TSCH_NAM_ALLITEMS__test_collection_a_bool ) == sizeof(boolean) && !boolean, LINE( "collection reused BOOL tag failed" ) );
    sint_value = 0;
    test( tsch_flater_read( &collection, &sint_value, TSCH_NAM_ALLITEMS__test_collection_a_sint ) == sizeof(sint_value) && sint_value == -456, LINE( "collection reused SINT tag failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_variadic), LINE( "variadic item failed" ) );
    tsch_flater_t variadic;
    test( tsch_flater_enter_scope( &variadic, &flat ), LINE( "variadic scope entry failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "first variadic reused FLAG tag failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "second variadic reused FLAG tag failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "third variadic reused FLAG tag failed" ) );

    sint_value = -34567;
    test( tsch_flater_init_output( &flat, &schema, output_message ), LINE( "allitems output initialization failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ) > 0, LINE( "flag write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_bool, &boolean ) > 0, LINE( "bool write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint, &uint_value ) > 0, LINE( "uint write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_sint, &sint_value ) > 0, LINE( "sint write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ) > 0, LINE( "FLOAT32 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ) > 0, LINE( "FLOAT64 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_utf8, utf8 ) > 0, LINE( "UTF8 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_blob, &blob ) > 0, LINE( "BLOB write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ) > 0, LINE( "repeated flag write failed" ) );
    test( (flat.idx == TSCH_NOTHING) && tsch_iter_is_end( &flat.iter ), LINE( "primitive writes must advance the flaterator to TE" ) );
    test( hexcompare( output_storage, "a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 a01f 00" ), LINE( "flaterator encoded reference differs" ) );

    printf( "   -- Testing signed integer writes into variadic FLOAT items\n" );
    test( tsch_flater_init_output( &flat, &schema, output_message ), LINE( "signed integer FLOAT output initialization failed" ) );
    test( tsch_flater_write_scope( &flat, TSCH_NAM_ALLITEMS__test_variadic, write_sint_float_variadic ), LINE( "signed integer FLOAT variadic write failed" ) );
    test( hexcompare( output_storage, "c302 b21f0400e440c6 be1f0800eb2af2548b11c3 00 00" ), LINE( "signed integer FLOAT variadic encoding differs" ) );
    test( (flat.idx == TSCH_NOTHING) && tsch_iter_is_end( &flat.iter ), LINE( "scope write must advance the flaterator to TE" ) );
    test( tsch_flater_init_input( &flat, &schema, output_message ), LINE( "signed integer FLOAT input initialization failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_variadic), LINE( "signed integer FLOAT variadic item failed" ) );
    test( tsch_flater_enter_scope( &variadic, &flat ), LINE( "signed integer FLOAT variadic scope entry failed" ) );
    float32_value = 0.0f;
    float64_value = 0.0;
    test( tsch_flater_read( &variadic, &float32_value, TSCH_NAM_ALLITEMS__test_variadic_a_float32 ) == sizeof(float32_value) && float32_value == -12345.0f, LINE( "signed integer FLOAT32 conversion failed" ) );
    test( tsch_flater_read( &variadic, &float64_value, TSCH_NAM_ALLITEMS__test_variadic_a_float64 ) == sizeof(float64_value) && float64_value == -1234567890123456.0, LINE( "signed integer FLOAT64 conversion failed" ) );

    uint8_t float64_through_float32[] = { 0xb2, 0x1f, 0x08, 0x7a, 0x70, 0x2f, 0xd3, 0xfc, 0xb0, 0x28, 0x40, 0x00 };
    uint8_t float32_through_float64[] = { 0xbe, 0x1f, 0x04, 0x1f, 0x85, 0x45, 0x41, 0x00 };
    tsch_blob_t evolution64 = { .buf = float64_through_float32, .len = sizeof(float64_through_float32) };
    tsch_blob_t evolution32 = { .buf = float32_through_float64, .len = sizeof(float32_through_float64) };
    test( tsch_flater_init_input( &flat, &schema, evolution64 ), LINE( "FLOAT64 evolution initialization failed" ) );
    float64_value = 0.0;
    test( tsch_flater_read( &flat, &float64_value, TSCH_NAM_ALLITEMS__test_float32 ) == sizeof(float64_value) && float64_value == 12.345678901234567, LINE( "FLOAT64 wire through FLOAT32 schema failed" ) );
    test( tsch_flater_init_input( &flat, &schema, evolution32 ), LINE( "FLOAT32 evolution initialization failed" ) );
    float32_value = 0.0f;
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float64 ) == sizeof(float32_value) && fabsf( float32_value - 12.345f ) <= 0.0005f, LINE( "FLOAT32 wire through FLOAT64 schema failed" ) );

    test( tsch_flater_init_output( &flat, &schema, output_message ), LINE( "non-finite output initialization failed" ) );
    float32_value = NAN;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ) == 0, LINE( "FLOAT32 NaN must be omitted" ) );
    float32_value = INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ) > 0, LINE( "FLOAT32 positive infinity write failed" ) );
    float32_value = -INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ) > 0, LINE( "FLOAT32 negative infinity write failed" ) );
    float64_value = INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ) > 0, LINE( "FLOAT64 positive infinity write failed" ) );
    float64_value = -INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ) > 0, LINE( "FLOAT64 negative infinity write failed" ) );
    test( hexcompare( output_storage, "b21f04ffff7f7f b21f04ffff7fff be1f08ffffffffffffef7f be1f08ffffffffffffefff 00" ), LINE( "non-finite encoding differs" ) );

    uint8_t wire_nan[] = { 0xb2, 0x1f, 0x04, 0x00, 0x00, 0xc0, 0x7f, 0x00 };
    uint8_t wire_infinity[] = { 0xb2, 0x1f, 0x04, 0x00, 0x00, 0x80, 0x7f, 0x00 };
    tsch_blob_t nan_message = { .buf = wire_nan, .len = sizeof(wire_nan) };
    tsch_blob_t infinity_message = { .buf = wire_infinity, .len = sizeof(wire_infinity) };
    test( tsch_flater_init_input( &flat, &schema, nan_message ), LINE( "wire NaN initialization failed" ) );
    float32_value = 1.0f;
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 ) == 0 && float32_value == 1.0f, LINE( "wire NaN must not produce a C value" ) );
    test( tsch_flater_init_input( &flat, &schema, infinity_message ), LINE( "wire infinity initialization failed" ) );
    float32_value = 0.0f;
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 ) == sizeof(float32_value) && float32_value == FLT_MAX, LINE( "wire infinity must clamp" ) );
    return ok;
}
