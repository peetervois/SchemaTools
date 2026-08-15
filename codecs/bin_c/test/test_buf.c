#include "testmain.h"
#include "../src/tschema_codec.h"

bool test_buf( void )
{
    char errorbuf[500];
    uint8_t storage[128];
    tsch_blob_t message = { .buf = storage, .len = sizeof(storage) };
    tsch_format_buf( &message );

    tsch_iter_t root = TSCH_ITER_INIT( message );
    test( !tsch_iter_next( &root ) && tsch_iter_is_end( &root ), LINE("empty message must end at TE") );

    test( tsch_iter_write_flag( &root, 1 ), LINE("writing TF failed") );
    uint32_t u32 = 300;
    test( tsch_iter_next( &root ) == false && tsch_iter_is_end( &root ), LINE("root must advance to TE") );
    test( tsch_iter_write( &root, 2, &u32 ) > 0, LINE("writing unsigned TV failed") );
    int32_t s32 = -65;
    test( !tsch_iter_next( &root ) && tsch_iter_is_end( &root ), LINE("root must advance to TE") );
    test( tsch_iter_write( &root, 3, &s32 ) > 0, LINE("writing signed TV failed") );
    tsch_blob_t blob = { .buf = (uint8_t *)"abc", .len = 3 };
    test( !tsch_iter_next( &root ) && tsch_iter_is_end( &root ), LINE("root must advance to TE") );
    test( tsch_iter_write( &root, 4, &blob ) == 3, LINE("writing TLV failed") );

    test( !tsch_iter_next( &root ) && tsch_iter_is_end( &root ), LINE("root must advance to TE") );
    test( tsch_iter_write_scope( &root, 5 ), LINE("writing TC failed") );
    tsch_iter_t child;
    test( tsch_iter_enter_scope( &child, &root ), LINE("entering TC failed") );
    test( child.idx == 0 && child.next == 0 && child.val == 0 &&
        child.blob.buf == root.blob.buf + root.next && child.blob.len == root.blob.len - root.next,
        LINE("child iterator must use scope-relative storage") );
    test( !tsch_iter_next( &child ) && tsch_iter_is_end( &child ), LINE("new child must point to TE") );
    bool boolean = true;
    test( tsch_iter_write( &child, 1, &boolean ) > 0, LINE("writing BOOL TV failed") );
    test( !tsch_iter_next( &child ) && tsch_iter_is_end( &child ), LINE("child must end at TE") );
    test( tsch_iter_write_scope( &child, 2 ), LINE("writing nested TC failed") );
    tsch_iter_t grandchild;
    test( tsch_iter_enter_scope( &grandchild, &child ), LINE("entering nested TC failed") );
    test( !tsch_iter_next( &grandchild ) && tsch_iter_is_end( &grandchild ), LINE("new grandchild must point to TE") );
    uint8_t u8 = 7;
    test( tsch_iter_write( &grandchild, 1, &u8 ) > 0, LINE("writing nested TV failed") );
    test( !tsch_iter_next( &grandchild ) && tsch_iter_write_end( &grandchild ), LINE("grandchild must close at TE") );
    test( !tsch_iter_next( &child ) && tsch_iter_is_end( &child ), LINE("child next must skip nested TC") );
    test( tsch_iter_write_end( &child ), LINE("child must close at TE") );

    tsch_iter_reset( &root );
    test( tsch_iter_next( &root ) && root.tag == 1 && root.lc == 0, LINE("TF decoding failed") );
    test( tsch_iter_next( &root ) && root.tag == 2 && root.lc == 1, LINE("UINT TV decoding failed") );
    u32 = 0;
    test( tsch_iter_read( &root, &u32 ) == sizeof(u32) && u32 == 300, LINE("UINT TV value failed") );
    test( tsch_iter_next( &root ) && root.tag == 3 && root.lc == 1, LINE("SINT TV decoding failed") );
    s32 = 0;
    test( tsch_iter_read( &root, &s32 ) == sizeof(s32) && s32 == -65, LINE("SINT TV value failed") );
    test( tsch_iter_next( &root ) && root.tag == 4 && root.lc == 2, LINE("TLV decoding failed") );
    uint8_t out[4] = { 0 };
    tsch_blob_t output = { .buf = out, .len = sizeof(out) };
    test( tsch_iter_read( &root, &output ) == 3 && memcmp( out, "abc", 3 ) == 0, LINE("TLV value failed") );
    test( tsch_iter_next( &root ) && root.tag == 5 && root.lc == 3, LINE("TC decoding failed") );

    tsch_iter_t independent;
    test( tsch_iter_enter_scope( &independent, &root ), LINE("independent scope init failed") );
    test( tsch_iter_next( &independent ) && independent.tag == 1, LINE("child BOOL missing") );
    boolean = false;
    test( tsch_iter_read( &independent, &boolean ) && boolean, LINE("child BOOL value failed") );
    test( tsch_iter_next( &independent ) && independent.tag == 2 && independent.lc == 3, LINE("nested TC missing") );
    test( !tsch_iter_next( &independent ) && tsch_iter_is_end( &independent ), LINE("child iteration must stop at its TE") );
    tsch_iter_reset( &independent );
    test( tsch_iter_next( &independent ) && independent.tag == 1,
        LINE("reset child must return to beginning of its scope") );
    test( !tsch_iter_next( &root ) && tsch_iter_is_end( &root ), LINE("root next must skip complete TC") );

    uint8_t small_storage[5] = { 0, 9, 8, 7, 6 };
    uint8_t expected[5];
    memcpy( expected, small_storage, sizeof(expected) );
    tsch_blob_t small = { .buf = small_storage, .len = sizeof(small_storage) };
    tsch_iter_t limited = TSCH_ITER_INIT( small );
    test( !tsch_iter_next( &limited ) && tsch_iter_is_end( &limited ), LINE("small message TE missing") );
    tsch_iter_t before = limited;
    u32 = UINT32_MAX;
    test( !tsch_iter_write( &limited, 9, &u32 ), LINE("oversized append must fail") );
    test( memcmp( small_storage, expected, sizeof(expected) ) == 0, LINE("failed append changed buffer") );
    test( memcmp( &limited, &before, sizeof(before) ) == 0, LINE("failed append changed iterator") );

    uint8_t exact_storage[4] = { 0 };
    tsch_blob_t exact_blob = { .buf = exact_storage, .len = sizeof(exact_storage) };
    tsch_iter_t exact = TSCH_ITER_INIT( exact_blob );
    test( !tsch_iter_next( &exact ) && tsch_iter_is_end( &exact ), LINE("exact-fit message TE missing") );
    test( tsch_iter_write_uint( &exact, 1, 300 ) == 2, LINE("exact-fit TV append failed") );
    test( exact.idx == 0 && exact.next == 3 && exact.val == 1 && exact.vlen == 2 &&
        exact.tag == 1 && exact.lc == 1 && exact_storage[3] == 0,
        LINE("exact-fit append produced incorrect iterator state") );

    uint8_t short_storage[3] = { 0, 0xa5, 0x5a };
    uint8_t short_expected[sizeof(short_storage)];
    memcpy( short_expected, short_storage, sizeof(short_storage) );
    tsch_blob_t short_blob = { .buf = short_storage, .len = sizeof(short_storage) };
    tsch_iter_t short_iter = TSCH_ITER_INIT( short_blob );
    test( !tsch_iter_next( &short_iter ) && tsch_iter_is_end( &short_iter ), LINE("short message TE missing") );
    before = short_iter;
    test( tsch_iter_write_uint( &short_iter, 1, 300 ) == 0, LINE("append without TE capacity must fail") );
    test( memcmp( short_storage, short_expected, sizeof(short_storage) ) == 0,
        LINE("capacity failure changed buffer") );
    test( memcmp( &short_iter, &before, sizeof(before) ) == 0,
        LINE("capacity failure changed iterator") );

    uint8_t wide_storage[32] = { 0 };
    tsch_blob_t wide_blob = { .buf = wide_storage, .len = sizeof(wide_storage) };
    tsch_iter_t wide = TSCH_ITER_INIT( wide_blob );
    test( !tsch_iter_next( &wide ) && tsch_iter_is_end( &wide ), LINE("wide message TE missing") );
    uint64_t u64 = UINT64_MAX;
    test( tsch_iter_write( &wide, 1, &u64 ) == 10, LINE("UINT64 TV write failed") );
    test( !tsch_iter_next( &wide ) && tsch_iter_is_end( &wide ), LINE("wide UINT must be followed by TE") );
    int64_t s64 = INT64_MIN;
    test( tsch_iter_write( &wide, 2, &s64 ) == 10, LINE("SINT64 TV write failed") );
    tsch_iter_reset( &wide );
    u64 = 0;
    test( tsch_iter_next( &wide ) && tsch_iter_read( &wide, &u64 ) == sizeof(u64) && u64 == UINT64_MAX,
        LINE("UINT64 TV read failed") );
    s64 = 0;
    test( tsch_iter_next( &wide ) && tsch_iter_read( &wide, &s64 ) == sizeof(s64) && s64 == INT64_MIN,
        LINE("SINT64 TV read failed") );

    uint8_t unterminated_root[] = { 0x05, 0x2a };
    tsch_blob_t bounded_blob = { .buf = unterminated_root, .len = sizeof(unterminated_root) };
    tsch_iter_t bounded = TSCH_ITER_INIT( bounded_blob );
    u8 = 0;
    test( tsch_iter_next( &bounded ) && tsch_iter_read( &bounded, &u8 ) == 1 && u8 == 42,
        LINE("bounded root TV failed") );
    test( !tsch_iter_next( &bounded ) && !tsch_iter_is_ok( &bounded ) && !tsch_iter_is_end( &bounded ),
        LINE("root blob boundary must be handled by the application") );

    uint8_t truncated_tv[] = { 0x05, 0x80 };
    tsch_blob_t truncated_tv_blob = { .buf = truncated_tv, .len = sizeof(truncated_tv) };
    tsch_iter_t malformed = TSCH_ITER_INIT( truncated_tv_blob );
    test( !tsch_iter_next( &malformed ) && !tsch_iter_is_ok( &malformed ),
        LINE("unterminated TV must invalidate the iterator") );

    uint8_t truncated_tc[] = { 0x07, 0x05, 0x01 };
    tsch_blob_t truncated_tc_blob = { .buf = truncated_tc, .len = sizeof(truncated_tc) };
    malformed = (tsch_iter_t)TSCH_ITER_INIT( truncated_tc_blob );
    test( tsch_iter_next( &malformed ) && malformed.lc == 3, LINE("truncated TC header must decode") );
    test( !tsch_iter_next( &malformed ) && !tsch_iter_is_ok( &malformed ),
        LINE("TC without TE must invalidate the iterator") );

    uint8_t tc_at_boundary[] = { 0x07 };
    tsch_blob_t tc_at_boundary_blob = { .buf = tc_at_boundary, .len = sizeof(tc_at_boundary) };
    malformed = (tsch_iter_t)TSCH_ITER_INIT( tc_at_boundary_blob );
    test( tsch_iter_next( &malformed ) && malformed.lc == 3, LINE("TC header at boundary must decode") );
    tsch_iter_t missing_scope;
    test( !tsch_iter_enter_scope( &missing_scope, &malformed ),
        LINE("scope entry must require readable or writable child storage") );

    return true;
}
