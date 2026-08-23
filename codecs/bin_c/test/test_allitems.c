#include "testmain.h"
#include "tschema_flaterator.h"
#include "tschema_allitems_schema.h"
#include <float.h>
#include <math.h>

static bool write_sint_float_variadic( tsch_flater_t *flat )
{
    int32_t float32_input = -12345;
    int64_t float64_input = -INT64_C( 1234567890123456 );
    bool ok = (flat != NULL);

    if( ok ) { ok = tsch_flater_write( flat, TSCH_NAM_ALLITEMS__test_variadic_a_float32, &float32_input ); }
    if( ok ) { ok = tsch_flater_write( flat, TSCH_NAM_ALLITEMS__test_variadic_a_float64, &float64_input ); }
    return ok;
}

static tsch_flater_error_reason_t recorded_reason;
static unsigned recorded_errors;
static bool recorded_veto;

static bool record_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... )
{
    (void)flat;
    recorded_reason = reason;
    recorded_errors++;
    return recorded_veto;
}

static bool delegated_strict_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... )
{
    va_list args;
    va_list policy_args;
    va_start( args, reason );
    va_copy( policy_args, args );
    bool veto = tsch_flater_strict_error_vcb( flat, reason, policy_args );
    va_end( policy_args );
    if( reason == TSCH_FLATER_SCHEMA_CLAMP_MAX )
    {
        tsch_ntype_t peer_type = (tsch_ntype_t)va_arg( args, int );
        uint64_t original = va_arg( args, uint64_t );
        veto = veto && (peer_type == TSCH_UINT16) && (original == 300);
    }
    va_end( args );
    recorded_reason = reason;
    recorded_errors++;
    return veto;
}

bool test_allitems( void )
{
    char errorbuf[200];
    static uint8_t reference[] = {
        0xa0, 0x1f, 0xa5, 0x1f, 0x00, 0xa9, 0x1f, 0x87, 0x8e, 0x02, 0xad, 0x1f, 0xf9, 0xf1, 0x7d,
        0xb2, 0x1f, 0x04, 0x1f, 0x85, 0x45, 0x41, 0xbe, 0x1f, 0x08, 0x7a, 0x70, 0x2f, 0xd3, 0xfc, 0xb0,
        0x28, 0x40, 0xb6, 0x1f, 0x10, 0x61, 0x62, 0x63, 0x64, 0xc3, 0xb6, 0xc3, 0xa4, 0xc3, 0xb5, 0xc3,
        0xbc, 0xc3, 0xb8, 0xc3, 0xa5, 0xba, 0x1f, 0x0f, 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56,
        0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90, 0xc1, 0x1f, 0xff, 0xff, 0x03, 0xc5, 0x1f, 0xff, 0xff,
        0xff, 0xff, 0x0f, 0xc9, 0x1f, 0xff, 0x01, 0xcd, 0x1f, 0x80, 0x80, 0x7e, 0xd1, 0x1f, 0x80, 0x80,
        0x80, 0x80, 0x78, 0xd5, 0x1f, 0x80, 0x7f, 0xa0, 0x1f, 0x00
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
    uint16_t uint16_value = UINT16_MAX;
    uint32_t uint32_value = UINT32_MAX;
    uint8_t uint8_value = UINT8_MAX;
    int16_t sint16_value = INT16_MIN;
    int32_t sint32_value = INT32_MIN;
    int8_t sint8_value = INT8_MIN;
    bool ok = tsch_schema_init( &schema, tschema_allitems_flatrows );

    printf( "   -- Testing allitems reference message\n" );
    tsch_blob_t empty_output = { 0 };
    test( !tsch_flater_init_output( &flat, &schema, empty_output, NULL ), LINE( "empty flaterator output storage must fail initialization" ) );
    tsch_iter_init_input( &iter, reference_message );
    test( tsch_iter_next( &iter ) && (iter.tag == 1000) && (iter.lc == 0), LINE( "iterator flag item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1001) && (iter.lc == 1), LINE( "iterator bool item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1002) && (iter.lc == 1), LINE( "iterator uint item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1003) && (iter.lc == 1), LINE( "iterator sint item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1004) && (iter.vlen == sizeof(float)), LINE( "iterator FLOAT32 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1007) && (iter.vlen == sizeof(double)), LINE( "iterator FLOAT64 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1005) && (iter.vlen == 16), LINE( "iterator UTF8 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1006) && (iter.vlen == sizeof(blob_bytes)), LINE( "iterator BLOB item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1008) && tsch_iter_read( &iter, &uint16_value ) && (uint16_value == UINT16_MAX), LINE( "iterator UINT16 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1009) && tsch_iter_read( &iter, &uint32_value ) && (uint32_value == UINT32_MAX), LINE( "iterator UINT32 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1010) && tsch_iter_read( &iter, &uint8_value ) && (uint8_value == UINT8_MAX), LINE( "iterator UINT8 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1011) && tsch_iter_read( &iter, &sint16_value ) && (sint16_value == INT16_MIN), LINE( "iterator SINT16 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1012) && tsch_iter_read( &iter, &sint32_value ) && (sint32_value == INT32_MIN), LINE( "iterator SINT32 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1013) && tsch_iter_read( &iter, &sint8_value ) && (sint8_value == INT8_MIN), LINE( "iterator SINT8 item failed" ) );
    test( tsch_iter_next( &iter ) && (iter.tag == 1000) && (iter.lc == 0) && !tsch_iter_next( &iter ) && tsch_iter_is_end( &iter ), LINE( "iterator root TE failed" ) );
    if( ok ) { ok = tsch_flater_init_input( &flat, &schema, reference_message, NULL ); }
    test( ok, LINE( "allitems schema initialization failed" ) );
    test( tsch_flater_read( &flat, &flag, TSCH_NAM_ALLITEMS__test_flag ) && flag, LINE( "flag decode failed" ) );
    test( tsch_flater_read( &flat, &boolean, TSCH_NAM_ALLITEMS__test_bool ) && (!boolean), LINE( "bool decode failed" ) );
    test( tsch_flater_read( &flat, &uint_value, TSCH_NAM_ALLITEMS__test_uint ) && (uint_value == 34567), LINE( "uint decode failed" ) );
    test( tsch_flater_read( &flat, &sint_value, TSCH_NAM_ALLITEMS__test_sint ) && (sint_value == -34567), LINE( "sint decode failed" ) );
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 ) && (fabsf( float32_value - 12.345f ) <= 0.0005f), LINE( "FLOAT32 decode failed" ) );
    test( tsch_flater_read( &flat, &float64_value, TSCH_NAM_ALLITEMS__test_float64 ) && (float64_value == 12.345678901234567), LINE( "FLOAT64 decode failed" ) );
    test( tsch_flater_read( &flat, &uint16_value, TSCH_NAM_ALLITEMS__test_uint16 ) && (uint16_value == UINT16_MAX), LINE( "UINT16 decode failed" ) );
    test( tsch_flater_read( &flat, &uint32_value, TSCH_NAM_ALLITEMS__test_uint32 ) && (uint32_value == UINT32_MAX), LINE( "UINT32 decode failed" ) );
    test( tsch_flater_read( &flat, &uint8_value, TSCH_NAM_ALLITEMS__test_uint8 ) && (uint8_value == UINT8_MAX), LINE( "UINT8 decode failed" ) );
    test( tsch_flater_read( &flat, &sint16_value, TSCH_NAM_ALLITEMS__test_sint16 ) && (sint16_value == INT16_MIN), LINE( "SINT16 decode failed" ) );
    test( tsch_flater_read( &flat, &sint32_value, TSCH_NAM_ALLITEMS__test_sint32 ) && (sint32_value == INT32_MIN), LINE( "SINT32 decode failed" ) );
    test( tsch_flater_read( &flat, &sint8_value, TSCH_NAM_ALLITEMS__test_sint8 ) && (sint8_value == INT8_MIN), LINE( "SINT8 decode failed" ) );

    uint8_t bool_uint = UINT8_MAX;
    int8_t bool_sint = INT8_MIN;
    test( tsch_flater_read( &flat, &bool_uint, TSCH_NAM_ALLITEMS__test_bool ) && (bool_uint == 0), LINE( "BOOL to unsigned integer conversion failed" ) );
    test( tsch_flater_read( &flat, &bool_sint, TSCH_NAM_ALLITEMS__test_bool ) && (bool_sint == 0), LINE( "BOOL to signed integer conversion failed" ) );

    printf( "   -- Testing scoped tags reused from root\n" );
    test( tsch_flater_init_input( &flat, &schema, scoped_message, NULL ), LINE( "scoped reference initialization failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_collection), LINE( "collection item failed" ) );
    tsch_flater_t collection;
    test( tsch_flater_enter_scope( &collection, &flat ), LINE( "collection scope entry failed" ) );
    test( tsch_flater_read( &collection, &flag, TSCH_NAM_ALLITEMS__test_collection_a_flag ) && flag, LINE( "collection reused FLAG tag failed" ) );
    test( tsch_flater_read( &collection, &boolean, TSCH_NAM_ALLITEMS__test_collection_a_bool ) && (!boolean), LINE( "collection reused BOOL tag failed" ) );
    sint_value = 0;
    test( tsch_flater_read( &collection, &sint_value, TSCH_NAM_ALLITEMS__test_collection_a_sint ) && (sint_value == -456), LINE( "collection reused SINT tag failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_variadic), LINE( "variadic item failed" ) );
    tsch_flater_t variadic;
    test( tsch_flater_enter_scope( &variadic, &flat ), LINE( "variadic scope entry failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "first variadic reused FLAG tag failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "second variadic reused FLAG tag failed" ) );
    test( tsch_flater_next( &variadic ) && (tsch_flater_tag_n( &variadic ) == TSCH_NAM_ALLITEMS__test_variadic_a_flag), LINE( "third variadic reused FLAG tag failed" ) );

    sint_value = -34567;
    test( tsch_flater_init_output( &flat, &schema, output_message, NULL ), LINE( "allitems output initialization failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ), LINE( "flag write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_bool, &boolean ), LINE( "bool write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint, &uint_value ), LINE( "uint write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_sint, &sint_value ), LINE( "sint write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ), LINE( "FLOAT32 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ), LINE( "FLOAT64 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_utf8, utf8 ), LINE( "UTF8 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_blob, &blob ), LINE( "BLOB write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint16, &uint16_value ), LINE( "UINT16 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint32, &uint32_value ), LINE( "UINT32 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint8, &uint8_value ), LINE( "UINT8 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_sint16, &sint16_value ), LINE( "SINT16 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_sint32, &sint32_value ), LINE( "SINT32 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_sint8, &sint8_value ), LINE( "SINT8 write failed" ) );
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ), LINE( "repeated flag write failed" ) );
    test( (flat.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &flat.iter ), LINE( "primitive writes must advance the flaterator to TE" ) );
    test( hexcompare( output_storage, "a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 c11fffff03 c51fffffffff0f c91fff01 cd1f80807e d11f8080808078 d51f807f a01f 00" ), LINE( "flaterator encoded reference differs" ) );

    printf( "   -- Testing fixed-width policy callbacks\n" );
    uint8_t empty_message_bytes[] = { 0 };
    tsch_blob_t empty_message = { .buf = empty_message_bytes, .len = sizeof(empty_message_bytes) };
    flag = true;
    test( tsch_flater_init_input( &flat, &schema, empty_message, NULL ) && tsch_flater_read( &flat, &flag, TSCH_NAM_ALLITEMS__test_flag ) && !flag, LINE( "absent FLAG must read as false" ) );

    uint16_t oversized_uint8 = 300;
    recorded_errors = 0;
    recorded_veto = false;
    test( tsch_flater_init_output( &flat, &schema, output_message, record_error_cb ) && tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint8, &oversized_uint8 ), LINE( "accepted schema clamp write failed" ) );
    test( (recorded_errors == 1) && (recorded_reason == TSCH_FLATER_SCHEMA_CLAMP_MAX) && flat.has_errors && hexcompare( output_storage, "c91fff01 00" ), LINE( "schema clamp callback or encoded value failed" ) );
    test( tsch_flater_reset( &flat ) == &flat && flat.has_errors && (tsch_flater_reset_errors( &flat ) == &flat) && !flat.has_errors, LINE( "flaterator error reset semantics failed" ) );

    recorded_errors = 0;
    test( tsch_flater_init_output( &flat, &schema, output_message, delegated_strict_error_cb ) && !tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint8, &oversized_uint8 ), LINE( "strict delegated clamp must veto writing" ) );
    test( (recorded_errors == 1) && flat.has_errors && tsch_iter_is_end( &flat.iter ) && (output_storage[0] == 0), LINE( "vetoed clamp must roll back and preserve diagnostics" ) );

    uint16_t wider_fitting = 42;
    recorded_errors = 0;
    recorded_veto = false;
    test( tsch_flater_init_output( &flat, &schema, output_message, record_error_cb ) && tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_uint8, &wider_fitting ), LINE( "fitting wider source write failed" ) );
    test( (recorded_errors == 1) && (recorded_reason == TSCH_FLATER_SOURCE_TYPE_WIDER) && hexcompare( output_storage, "c91f2a 00" ), LINE( "wider source diagnostic failed" ) );

    flag = false;
    recorded_errors = 0;
    test( tsch_flater_init_output( &flat, &schema, output_message, record_error_cb ) && tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ), LINE( "accepted false FLAG omission must succeed" ) );
    test( (recorded_errors == 1) && (recorded_reason == TSCH_FLATER_FLAG_FALSE_OMITTED) && flat.has_errors && (output_storage[0] == 0), LINE( "false FLAG omission diagnostic failed" ) );
    recorded_veto = true;
    test( tsch_flater_init_output( &flat, &schema, output_message, record_error_cb ) && !tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_flag, &flag ) && flat.has_errors && (output_storage[0] == 0), LINE( "vetoed false FLAG omission failed" ) );

    uint8_t uint8_overflow_bytes[] = { 0xc9, 0x1f, 0xac, 0x02, 0x00 };
    tsch_blob_t uint8_overflow_message = { .buf = uint8_overflow_bytes, .len = sizeof(uint8_overflow_bytes) };
    uint16_value = 0;
    test( tsch_flater_init_input( &flat, &schema, uint8_overflow_message, tsch_flater_strict_error_cb ) && !tsch_flater_read( &flat, &uint16_value, TSCH_NAM_ALLITEMS__test_uint8 ) && (uint16_value == UINT8_MAX) && flat.has_errors, LINE( "strict schema-bound read must return clamped value with failure" ) );
    uint8_value = 0;
    recorded_errors = 0;
    recorded_veto = false;
    test( tsch_flater_init_input( &flat, &schema, uint8_overflow_message, record_error_cb ) && tsch_flater_read( &flat, &uint8_value, TSCH_NAM_ALLITEMS__test_uint8 ) && (uint8_value == UINT8_MAX), LINE( "accepted equal-bound read clamp failed" ) );
    test( (recorded_errors == 1) && (recorded_reason == TSCH_FLATER_SCHEMA_CLAMP_MAX), LINE( "equal schema/destination boundary must report schema" ) );

    uint8_t destination_overflow_bytes[] = { 0xa9, 0x1f, 0xac, 0x02, 0x00 };
    tsch_blob_t destination_overflow_message = { .buf = destination_overflow_bytes, .len = sizeof(destination_overflow_bytes) };
    uint8_value = 0;
    recorded_errors = 0;
    test( tsch_flater_init_input( &flat, &schema, destination_overflow_message, record_error_cb ) && tsch_flater_read( &flat, &uint8_value, TSCH_NAM_ALLITEMS__test_uint ) && (uint8_value == UINT8_MAX), LINE( "accepted destination-bound read clamp failed" ) );
    test( (recorded_errors == 1) && (recorded_reason == TSCH_FLATER_DESTINATION_CLAMP_MAX), LINE( "destination-bound reason failed" ) );

    printf( "   -- Testing signed integer writes into variadic FLOAT items\n" );
    test( tsch_flater_init_output( &flat, &schema, output_message, NULL ), LINE( "signed integer FLOAT output initialization failed" ) );
    test( tsch_flater_scope_creator( &flat, TSCH_NAM_ALLITEMS__test_variadic, write_sint_float_variadic ), LINE( "signed integer FLOAT variadic write failed" ) );
    test( hexcompare( output_storage, "c302 b21f0400e440c6 be1f0800eb2af2548b11c3 00 00" ), LINE( "signed integer FLOAT variadic encoding differs" ) );
    test( (flat.tree.idx == TSCH_NOTHING) && tsch_iter_is_end( &flat.iter ), LINE( "scope write must advance the flaterator to TE" ) );
    test( tsch_flater_init_input( &flat, &schema, output_message, NULL ), LINE( "signed integer FLOAT input initialization failed" ) );
    test( tsch_flater_next( &flat ) && (tsch_flater_tag_n( &flat ) == TSCH_NAM_ALLITEMS__test_variadic), LINE( "signed integer FLOAT variadic item failed" ) );
    test( tsch_flater_enter_scope( &variadic, &flat ), LINE( "signed integer FLOAT variadic scope entry failed" ) );
    float32_value = 0.0f;
    float64_value = 0.0;
    test( tsch_flater_read( &variadic, &float32_value, TSCH_NAM_ALLITEMS__test_variadic_a_float32 ) && (float32_value == -12345.0f), LINE( "signed integer FLOAT32 conversion failed" ) );
    test( tsch_flater_read( &variadic, &float64_value, TSCH_NAM_ALLITEMS__test_variadic_a_float64 ) && (float64_value == -1234567890123456.0), LINE( "signed integer FLOAT64 conversion failed" ) );

    uint8_t float64_through_float32[] = { 0xb2, 0x1f, 0x08, 0x7a, 0x70, 0x2f, 0xd3, 0xfc, 0xb0, 0x28, 0x40, 0x00 };
    uint8_t float32_through_float64[] = { 0xbe, 0x1f, 0x04, 0x1f, 0x85, 0x45, 0x41, 0x00 };
    tsch_blob_t evolution64 = { .buf = float64_through_float32, .len = sizeof(float64_through_float32) };
    tsch_blob_t evolution32 = { .buf = float32_through_float64, .len = sizeof(float32_through_float64) };
    test( tsch_flater_init_input( &flat, &schema, evolution64, NULL ), LINE( "FLOAT64 evolution initialization failed" ) );
    float64_value = 0.0;
    test( tsch_flater_read( &flat, &float64_value, TSCH_NAM_ALLITEMS__test_float32 ) && (float64_value == 12.345678901234567), LINE( "FLOAT64 wire through FLOAT32 schema failed" ) );
    test( tsch_flater_init_input( &flat, &schema, evolution32, NULL ), LINE( "FLOAT32 evolution initialization failed" ) );
    float32_value = 0.0f;
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float64 ) && (fabsf( float32_value - 12.345f ) <= 0.0005f), LINE( "FLOAT32 wire through FLOAT64 schema failed" ) );

    uint8_t malformed_float_bytes[] = { 0xb2, 0x1f, 0x03, 0x00, 0x00, 0x00, 0x00 };
    tsch_blob_t malformed_float = { .buf = malformed_float_bytes, .len = sizeof(malformed_float_bytes) };
    test( tsch_flater_init_input( &flat, &schema, malformed_float, NULL ) && !tsch_flater_next( &flat ) && flat.has_errors, LINE( "FLOAT item with unsupported wire width must be rejected" ) );

    test( tsch_flater_init_output( &flat, &schema, output_message, NULL ), LINE( "non-finite output initialization failed" ) );
    float32_value = NAN;
    test( !tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ), LINE( "FLOAT32 NaN must be omitted" ) );
    float32_value = INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ), LINE( "FLOAT32 positive infinity write failed" ) );
    float32_value = -INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float32, &float32_value ), LINE( "FLOAT32 negative infinity write failed" ) );
    float64_value = INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ), LINE( "FLOAT64 positive infinity write failed" ) );
    float64_value = -INFINITY;
    test( tsch_flater_write( &flat, TSCH_NAM_ALLITEMS__test_float64, &float64_value ), LINE( "FLOAT64 negative infinity write failed" ) );
    test( hexcompare( output_storage, "b21f04ffff7f7f b21f04ffff7fff be1f08ffffffffffffef7f be1f08ffffffffffffefff 00" ), LINE( "non-finite encoding differs" ) );

    uint8_t wire_nan[] = { 0xb2, 0x1f, 0x04, 0x00, 0x00, 0xc0, 0x7f, 0x00 };
    uint8_t wire_infinity[] = { 0xb2, 0x1f, 0x04, 0x00, 0x00, 0x80, 0x7f, 0x00 };
    tsch_blob_t nan_message = { .buf = wire_nan, .len = sizeof(wire_nan) };
    tsch_blob_t infinity_message = { .buf = wire_infinity, .len = sizeof(wire_infinity) };
    test( tsch_flater_init_input( &flat, &schema, nan_message, NULL ), LINE( "wire NaN initialization failed" ) );
    float32_value = 1.0f;
    test( (!tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 )) && (float32_value == 1.0f), LINE( "wire NaN must not produce a C value" ) );
    test( tsch_flater_init_input( &flat, &schema, infinity_message, NULL ), LINE( "wire infinity initialization failed" ) );
    float32_value = 0.0f;
    test( tsch_flater_read( &flat, &float32_value, TSCH_NAM_ALLITEMS__test_float32 ) && (float32_value == FLT_MAX), LINE( "wire infinity must clamp" ) );
    return ok;
}
