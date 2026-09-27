#include "testmain.h"
#include "../src/tschema_iterator.h"

bool test_buf( void )
{
    char errorbuf[500];
    uint8_t slice_storage[] = { 1, 2, 3, 4 };
    tsch_blob_t slice_source = { .buf = slice_storage, .len = sizeof(slice_storage) };
    tsch_blob_t slice = { .buf = slice_storage, .len = 1 };
    test( tsch_blob_slice( &slice, &slice_source, 1, 2 ) == &slice && slice.buf == &slice_storage[1] && slice.len == 2,
        LINE("blob slice must reference the requested range") );
    test( tsch_blob_slice( &slice, &slice_source, sizeof(slice_storage), 0 ) == &slice &&
        slice.buf == &slice_storage[sizeof(slice_storage)] && slice.len == 0, LINE("empty blob slice must be valid") );
    test( tsch_blob_slice( &slice, &slice_source, 3, 2 ) == NULL && slice.buf == NULL && slice.len == 0,
        LINE("out-of-range blob slice must fail and clear result") );
    slice.buf = slice_storage;
    slice.len = sizeof(slice_storage);
    test( tsch_blob_slice( &slice, NULL, 0, 0 ) == NULL && slice.buf == NULL && slice.len == 0,
        LINE("null blob source must fail and clear result") );
    test( tsch_blob_slice( NULL, &slice_source, 0, 1 ) == NULL, LINE("null blob result must fail") );

    uint8_t free_storage[8] = { 0 };
    tsch_blob_t free_blob = { .buf = free_storage, .len = sizeof(free_storage) };
    tsch_iter_t free_iter;
    test( tsch_iter_init_output( &free_iter, free_blob ) == &free_iter, LINE("output iterator initialization failed") );
    test( tsch_iter_init_output( NULL, free_blob ) == NULL, LINE("null output iterator must fail initialization") );
    tsch_blob_t empty_output = { 0 };
    test( tsch_iter_init_output( &free_iter, empty_output ) == NULL, LINE("empty output storage must fail initialization") );
    test( tsch_iter_init_output( &free_iter, free_blob ) == &free_iter, LINE("output iterator reinitialization failed") );
    test( tsch_iter_buff_free( NULL ) == 0, LINE("null iterator must have no free buffer space") );
    test( tsch_iter_buff_free( &free_iter ) == sizeof(free_storage) - 1, LINE("formatted buffer must reserve one byte for TE") );
    test( !tsch_iter_next( &free_iter ) && tsch_iter_is_end( &free_iter ), LINE("free-space test buffer TE missing") );
    test( tsch_iter_write_flag( &free_iter, 1 ), LINE("free-space test flag write failed") );
    test( tsch_iter_buff_free( &free_iter ) == sizeof(free_storage) - 2, LINE("appended item must reduce free space by its encoded size") );
    tsch_blob_t empty_value = { .buf = NULL, .len = 0 };
    test( tsch_iter_write_blob( &free_iter, 2, &empty_value ), LINE( "empty BLOB write must succeed" ) );
    test( tsch_iter_write_utf8( &free_iter, 3, "" ), LINE( "empty UTF8 write must succeed" ) );
    tsch_iter_t before_invalid_write = free_iter;
    test( !tsch_iter_write_blob( &free_iter, 4, NULL ), LINE( "null BLOB write must fail" ) );
    test( !tsch_iter_write_utf8( &free_iter, 4, NULL ), LINE( "null UTF8 write must fail" ) );
    test( memcmp( &free_iter, &before_invalid_write, sizeof(free_iter) ) == 0, LINE( "rejected value writes must preserve the iterator" ) );
    uint8_t malformed_storage[] = { 0x05, 0x80 };
    tsch_blob_t malformed_free_blob = { .buf = malformed_storage, .len = sizeof(malformed_storage) };
    tsch_iter_t malformed_free_iter = TSCH_ITER_INIT( malformed_free_blob );
    test( tsch_iter_buff_free( &malformed_free_iter ) == 0, LINE("malformed buffer must not report free space") );

    uint8_t sized_storage[140] = { 0 };
    tsch_blob_t sized_blob = { .buf = sized_storage, .len = sizeof(sized_storage) };
    tsch_iter_t sized_iter;
    test( tsch_iter_init_output( &sized_iter, sized_blob ) == &sized_iter, LINE("TLV-size output initialization failed") );
    test( tsch_tlv_size( 1, 0 ) == 2, LINE("empty one-byte-tag TLV must use tag and length bytes") );
    test( tsch_tlv_size( 32, 128 ) == 132, LINE("multi-byte tag and length must be included in TLV size") );
    test( tsch_tlv_size( TSCH_NOTHING >> 2, 0 ) == 6, LINE("largest encodable tag must use five tag bytes") );
    test( tsch_tlv_size( (TSCH_NOTHING >> 2) + 1, 0 ) == 0, LINE("unencodable tag must have zero TLV size") );
    test( !tsch_iter_next( &sized_iter ) && tsch_iter_is_end( &sized_iter ), LINE("TLV-size test buffer TE missing") );
    test( tsch_iter_write_typX( &sized_iter, 32, NULL, 128 ), LINE("TLV-size test item write failed") );
    test( tsch_tlv_size( 32, 128 ) == sized_iter.idx, LINE("TLV size must equal the emitted item size without TE") );

    uint8_t storage[128];
    tsch_blob_t message = { .buf = storage, .len = sizeof(storage) };
    tsch_iter_t root;
    test( tsch_iter_init_output( &root, message ) == &root, LINE("message output initialization failed") );
    test( tsch_iter_write_flag( &root, 1 ), LINE("writing TF failed") );
    uint32_t u32 = 300;
    test( tsch_iter_is_end( &root ), LINE("TF write must advance to TE") );
    test( tsch_iter_write( &root, 2, &u32 ), LINE("writing unsigned TV failed") );
    int32_t s32 = -65;
    test( tsch_iter_is_end( &root ), LINE("UINT write must advance to TE") );
    test( tsch_iter_write( &root, 3, &s32 ), LINE("writing signed TV failed") );
    tsch_blob_t blob = { .buf = (uint8_t *)"abc", .len = 3 };
    test( tsch_iter_is_end( &root ), LINE("SINT write must advance to TE") );
    test( tsch_iter_write( &root, 4, &blob ), LINE("writing TLV failed") );

    test( tsch_iter_is_end( &root ), LINE("TLV write must advance to TE") );
    tsch_iter_t child;
    test( tsch_iter_write_scope( &child, &root, 5 ), LINE("writing and entering TC failed") );
    test( child.idx == 0 && child.next == 1 && child.val == TSCH_NOTHING && child.blob.buf == root.blob.buf + root.next && child.blob.len == root.blob.len - root.next - 1,
        LINE("output child iterator must reserve its parent TE") );
    test( tsch_iter_is_end( &child ), LINE("new child must point to decoded TE") );
    bool boolean = true;
    test( tsch_iter_write( &child, 1, &boolean ), LINE("writing BOOL TV failed") );
    test( tsch_iter_is_end( &child ), LINE("BOOL write must stop at child TE") );
    tsch_iter_t grandchild;
    test( tsch_iter_write_scope( &grandchild, &child, 2 ), LINE("writing and entering nested TC failed") );
    test( grandchild.blob.len == child.blob.len - child.next - 1, LINE("each nested output scope must reserve one additional parent TE") );
    test( tsch_iter_is_end( &grandchild ), LINE("new grandchild must point to decoded TE") );
    uint8_t u8 = 7;
    test( tsch_iter_write( &grandchild, 1, &u8 ), LINE("writing nested TV failed") );
    tsch_iter_t wrong_parent = root;
    tsch_iter_t grandchild_before = grandchild;
    tsch_iter_t wrong_parent_before = wrong_parent;
    grandchild.blob.buf[grandchild.next] = 0xa5;
    test( !tsch_iter_write_end( &grandchild, &wrong_parent ),
        LINE("closing with unrelated parent must fail") );
    test( memcmp( &grandchild, &grandchild_before, sizeof(grandchild) ) == 0 &&
        memcmp( &wrong_parent, &wrong_parent_before, sizeof(wrong_parent) ) == 0 &&
        grandchild.blob.buf[grandchild.next] == 0xa5,
        LINE("failed scope close must preserve both iterators and buffer") );
    test( tsch_iter_is_end( &grandchild ) && tsch_iter_write_end( &grandchild, &child ),
        LINE("grandchild must close at TE") );
    test( !tsch_iter_is_ok( &grandchild ) && tsch_iter_is_end( &child ),
        LINE("closing grandchild must invalidate it and advance child") );
    test( tsch_iter_write_end( &child, &root ), LINE("child must close at TE") );
    test( !tsch_iter_is_ok( &child ) && tsch_iter_is_end( &root ),
        LINE("closing child must invalidate it and advance root") );

    tsch_iter_t another_end = root;
    test( tsch_iter_is_end_multiple( &root, &another_end, NULL ),
        LINE("multiple end check rejected valid iterators") );
    another_end.tag = 1;
    test( !tsch_iter_is_end_multiple( &root, &another_end, NULL ),
        LINE("multiple end check accepted a non-TE iterator") );
    test( !tsch_iter_is_end_multiple( NULL ),
        LINE("multiple end check must require at least one iterator") );

    tsch_iter_reset( &root );
    test( tsch_iter_next( &root ) && root.tag == 1 && root.lc == 0, LINE("TF decoding failed") );
    test( tsch_iter_next( &root ) && root.tag == 2 && root.lc == 1, LINE("UINT TV decoding failed") );
    u32 = 0;
    test( tsch_iter_read( &root, &u32 ) && (u32 == 300), LINE("UINT TV value failed") );
    test( tsch_iter_next( &root ) && root.tag == 3 && root.lc == 1, LINE("SINT TV decoding failed") );
    s32 = 0;
    test( tsch_iter_read( &root, &s32 ) && (s32 == -65), LINE("SINT TV value failed") );
    test( tsch_iter_next( &root ) && root.tag == 4 && root.lc == 2, LINE("TLV decoding failed") );
    uint8_t out[4] = { 0 };
    tsch_blob_t output = { .buf = out, .len = sizeof(out) };
    test( tsch_iter_read( &root, &output ) && (output.len == 3) && (memcmp( out, "abc", 3 ) == 0), LINE("TLV value failed") );
    uint8_t small_out[2] = { 0xa5, 0x5a };
    tsch_blob_t small_output = { .buf = small_out, .len = sizeof(small_out) };
    test( !tsch_iter_read( &root, &small_output ), LINE( "undersized BLOB destination must fail" ) );
    test( (small_output.len == sizeof(small_out)) && (small_out[0] == 0xa5) && (small_out[1] == 0x5a), LINE( "failed BLOB read must preserve destination" ) );
    test( tsch_iter_next( &root ) && root.tag == 5 && root.lc == 3, LINE("TC decoding failed") );

    uint8_t empty_tlv[] = { 0x06, 0x00, 0x00 };
    tsch_blob_t empty_message = { .buf = empty_tlv, .len = sizeof(empty_tlv) };
    tsch_iter_t empty_iter = TSCH_ITER_INIT( empty_message );
    tsch_blob_t empty_read_output = { .buf = NULL, .len = 0 };
    test( tsch_iter_next( &empty_iter ) && tsch_iter_read( &empty_iter, &empty_read_output ) && (empty_read_output.len == 0), LINE( "empty BLOB read must succeed" ) );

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
    tsch_iter_t limited;
    test( tsch_iter_init_output( &limited, small ) == &limited, LINE("limited output initialization failed") );
    test( !tsch_iter_next( &limited ) && tsch_iter_is_end( &limited ), LINE("small message TE missing") );
    tsch_iter_t before = limited;
    u32 = UINT32_MAX;
    test( !tsch_iter_write( &limited, 9, &u32 ), LINE("oversized append must fail") );
    test( memcmp( small_storage, expected, sizeof(expected) ) == 0, LINE("failed append changed buffer") );
    test( memcmp( &limited, &before, sizeof(before) ) == 0, LINE("failed append changed iterator") );

    uint8_t exact_storage[4] = { 0 };
    tsch_blob_t exact_blob = { .buf = exact_storage, .len = sizeof(exact_storage) };
    tsch_iter_t exact;
    test( tsch_iter_init_output( &exact, exact_blob ) == &exact, LINE("exact output initialization failed") );
    test( !tsch_iter_next( &exact ) && tsch_iter_is_end( &exact ), LINE("exact-fit message TE missing") );
    test( tsch_iter_write_uint( &exact, 1, 300 ), LINE("exact-fit TV append failed") );
    test( exact.idx == 3 && exact.next == 4 && tsch_iter_is_end( &exact ) && exact_storage[3] == 0,
        LINE("exact-fit append must finish at TE") );

    uint8_t exact_scope_storage[4] = { 0xa5, 0xa5, 0xa5, 0xa5 };
    tsch_blob_t exact_scope_blob = { .buf = exact_scope_storage, .len = sizeof(exact_scope_storage) };
    tsch_iter_t exact_scope_parent;
    tsch_iter_t exact_scope_child;
    test( tsch_iter_init_output( &exact_scope_parent, exact_scope_blob ) == &exact_scope_parent, LINE("exact scope output initialization failed") );
    test( !tsch_iter_next( &exact_scope_parent ) && tsch_iter_is_end( &exact_scope_parent ), LINE("exact scope root TE missing") );
    test( tsch_iter_write_scope( &exact_scope_child, &exact_scope_parent, 5 ) && (exact_scope_child.blob.len == 2), LINE("exact scope open must exclude its parent TE") );
    test( tsch_iter_is_end( &exact_scope_child ), LINE("exact scope child decoded TE missing") );
    test( tsch_iter_write_flag( &exact_scope_child, 1 ), LINE("exact scope child item write failed") );
    tsch_iter_t exact_scope_before = exact_scope_child;
    test( !tsch_iter_write_flag( &exact_scope_child, 2 ) && (memcmp( &exact_scope_child, &exact_scope_before, sizeof(exact_scope_child) ) == 0) && (exact_scope_storage[3] == 0xa5),
        LINE("child writer must not consume its reserved parent TE") );
    test( tsch_iter_write_end( &exact_scope_child, &exact_scope_parent ) && tsch_iter_is_end( &exact_scope_parent ), LINE("exact scope close must use its reserved parent TE") );
    test( memcmp( exact_scope_storage, "\x17\x04\x00\x00", sizeof(exact_scope_storage) ) == 0, LINE("exact scope encoding differs") );

    uint8_t atomic_scope_storage[4] = { 0xa5, 0xa5, 0xa5, 0xa5 };
    tsch_blob_t atomic_scope_blob = { .buf = atomic_scope_storage, .len = sizeof(atomic_scope_storage) };
    tsch_iter_t atomic_scope_parent;
    test( tsch_iter_init_output( &atomic_scope_parent, atomic_scope_blob ) == &atomic_scope_parent, LINE("atomic scope output initialization failed") );
    test( !tsch_iter_next( &atomic_scope_parent ) && tsch_iter_is_end( &atomic_scope_parent ), LINE("atomic scope root TE missing") );
    tsch_iter_t atomic_scope_child;
    memset( &atomic_scope_child, 0x5a, sizeof(atomic_scope_child) );
    tsch_iter_t atomic_scope_parent_before = atomic_scope_parent;
    tsch_iter_t atomic_scope_child_before = atomic_scope_child;
    uint8_t atomic_scope_before[sizeof(atomic_scope_storage)];
    memcpy( atomic_scope_before, atomic_scope_storage, sizeof(atomic_scope_before) );
    test( !tsch_iter_write_scope( NULL, &atomic_scope_parent, 32 ) && !tsch_iter_write_scope( &atomic_scope_child, NULL, 32 ) && !tsch_iter_write_scope( &atomic_scope_parent, &atomic_scope_parent, 32 ) && !tsch_iter_write_scope( &atomic_scope_child, &atomic_scope_parent, (TSCH_NOTHING >> 2) + 1 ), LINE("atomic scope open must reject null, aliased, or unencodable arguments") );
    test( (memcmp( &atomic_scope_parent, &atomic_scope_parent_before, sizeof(atomic_scope_parent) ) == 0) && (memcmp( &atomic_scope_child, &atomic_scope_child_before, sizeof(atomic_scope_child) ) == 0) && (memcmp( atomic_scope_storage, atomic_scope_before, sizeof(atomic_scope_storage) ) == 0), LINE("invalid atomic scope open changed iterator or buffer state") );

    for( tsch_size_t capacity = 1; capacity < sizeof(atomic_scope_storage); capacity++ )
    {
        memset( atomic_scope_storage, 0xa5, sizeof(atomic_scope_storage) );
        atomic_scope_blob.len = capacity;
        test( tsch_iter_init_output( &atomic_scope_parent, atomic_scope_blob ) == &atomic_scope_parent, LINE("tight atomic scope output initialization failed") );
        test( !tsch_iter_next( &atomic_scope_parent ) && tsch_iter_is_end( &atomic_scope_parent ), LINE("tight atomic scope root TE missing") );
        memset( &atomic_scope_child, 0x5a, sizeof(atomic_scope_child) );
        atomic_scope_parent_before = atomic_scope_parent;
        atomic_scope_child_before = atomic_scope_child;
        memcpy( atomic_scope_before, atomic_scope_storage, sizeof(atomic_scope_before) );
        test( !tsch_iter_write_scope( &atomic_scope_child, &atomic_scope_parent, 32 ), LINE("atomic scope open must fail below its exact capacity") );
        test( (memcmp( &atomic_scope_parent, &atomic_scope_parent_before, sizeof(atomic_scope_parent) ) == 0) && (memcmp( &atomic_scope_child, &atomic_scope_child_before, sizeof(atomic_scope_child) ) == 0) && (memcmp( atomic_scope_storage, atomic_scope_before, sizeof(atomic_scope_storage) ) == 0), LINE("tight atomic scope failure changed iterator or buffer state") );
    }
    atomic_scope_blob.len = sizeof(atomic_scope_storage);
    test( tsch_iter_init_output( &atomic_scope_parent, atomic_scope_blob ) == &atomic_scope_parent, LINE("exact atomic scope output initialization failed") );
    memset( &atomic_scope_child, 0x5a, sizeof(atomic_scope_child) );
    test( tsch_iter_write_scope( &atomic_scope_child, &atomic_scope_parent, 32 ) && tsch_iter_is_end( &atomic_scope_child ) && (atomic_scope_child.blob.len == 1), LINE("exact atomic scope open must return a child positioned at TE") );
    test( tsch_iter_write_end( &atomic_scope_child, &atomic_scope_parent ) && tsch_iter_is_end( &atomic_scope_parent ), LINE("exact atomic scope must close successfully") );

    uint8_t short_storage[3] = { 0, 0xa5, 0x5a };
    uint8_t short_expected[sizeof(short_storage)];
    memcpy( short_expected, short_storage, sizeof(short_storage) );
    tsch_blob_t short_blob = { .buf = short_storage, .len = sizeof(short_storage) };
    tsch_iter_t short_iter;
    test( tsch_iter_init_output( &short_iter, short_blob ) == &short_iter, LINE("short output initialization failed") );
    test( !tsch_iter_next( &short_iter ) && tsch_iter_is_end( &short_iter ), LINE("short message TE missing") );
    before = short_iter;
    test( !tsch_iter_write_uint( &short_iter, 1, 300 ), LINE("append without TE capacity must fail") );
    test( memcmp( short_storage, short_expected, sizeof(short_storage) ) == 0,
        LINE("capacity failure changed buffer") );
    test( memcmp( &short_iter, &before, sizeof(before) ) == 0,
        LINE("capacity failure changed iterator") );

    uint8_t populated_storage[] = { 0x05, 0x01, 0x00, 0xa5 };
    uint8_t populated_expected[sizeof(populated_storage)];
    memcpy( populated_expected, populated_storage, sizeof(populated_storage) );
    tsch_blob_t populated_blob = { .buf = populated_storage, .len = sizeof(populated_storage) };
    tsch_iter_t populated = TSCH_ITER_INIT( populated_blob );
    before = populated;
    test( !tsch_iter_write_uint( &populated, 2, 1 ),
        LINE("clean iterator must not append before finding the existing end") );
    test( memcmp( populated_storage, populated_expected, sizeof(populated_storage) ) == 0 &&
        memcmp( &populated, &before, sizeof(before) ) == 0,
        LINE("failed clean-iterator write changed input or iterator") );

    uint8_t wide_storage[32] = { 0 };
    tsch_blob_t wide_blob = { .buf = wide_storage, .len = sizeof(wide_storage) };
    tsch_iter_t wide;
    test( tsch_iter_init_output( &wide, wide_blob ) == &wide, LINE("wide output initialization failed") );
    test( !tsch_iter_next( &wide ) && tsch_iter_is_end( &wide ), LINE("wide message TE missing") );
    uint64_t u64 = UINT64_MAX;
    test( tsch_iter_write( &wide, 1, &u64 ), LINE("UINT64 TV write failed") );
    test( tsch_iter_is_end( &wide ), LINE("wide UINT write must advance to TE") );
    tsch_size_t sint_start = wide.idx;
    int64_t s64 = INT64_MIN;
    test( tsch_iter_write( &wide, 2, &s64 ), LINE("SINT64 TV write failed") );
    uint8_t sint_min_wire[] = { 0x09, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7f, 0x00 };
    test( (wide.idx == sint_start + sizeof(sint_min_wire) - 1) &&
        (memcmp( wide_storage + sint_start, sint_min_wire, sizeof(sint_min_wire) ) == 0),
        LINE("SINT64 minimum must retain all sign bits in the tenth VLSINT byte") );
    tsch_blob_t sint_min_blob = { .buf = sint_min_wire, .len = sizeof(sint_min_wire) };
    tsch_iter_t sint_min_input = TSCH_ITER_INIT( sint_min_blob );
    s64 = 0;
    test( tsch_iter_next( &sint_min_input ) && tsch_iter_read( &sint_min_input, &s64 ) && (s64 == INT64_MIN),
        LINE("fixed ten-byte SINT64 minimum must decode exactly") );
    uint8_t narrow_storage[16] = { 0 };
    tsch_blob_t narrow_blob = { .buf = narrow_storage, .len = sizeof(narrow_storage) };
    tsch_iter_t narrow;
    uint8_t sint16_min_wire[] = { 0x09, 0x80, 0x80, 0x7e, 0x00 };
    int16_t s16 = INT16_MIN;
    test( (tsch_iter_init_output( &narrow, narrow_blob ) == &narrow) && !tsch_iter_next( &narrow ) && tsch_iter_write( &narrow, 2, &s16 ) &&
        (memcmp( narrow_storage, sint16_min_wire, sizeof(sint16_min_wire) ) == 0), LINE("SINT16 minimum must retain high sign bits in its third VLSINT byte") );
    tsch_blob_t sint16_min_blob = { .buf = sint16_min_wire, .len = sizeof(sint16_min_wire) };
    tsch_iter_t sint16_min_input = TSCH_ITER_INIT( sint16_min_blob );
    s16 = 0;
    test( tsch_iter_next( &sint16_min_input ) && tsch_iter_read( &sint16_min_input, &s16 ) && (s16 == INT16_MIN),
        LINE("fixed three-byte SINT16 minimum must decode exactly") );
    uint8_t sint32_min_wire[] = { 0x09, 0x80, 0x80, 0x80, 0x80, 0x78, 0x00 };
    int32_t sint32_min_value = INT32_MIN;
    test( (tsch_iter_init_output( &narrow, narrow_blob ) == &narrow) && !tsch_iter_next( &narrow ) && tsch_iter_write( &narrow, 2, &sint32_min_value ) &&
        (memcmp( narrow_storage, sint32_min_wire, sizeof(sint32_min_wire) ) == 0), LINE("SINT32 minimum must retain high sign bits in its fifth VLSINT byte") );
    tsch_blob_t sint32_min_blob = { .buf = sint32_min_wire, .len = sizeof(sint32_min_wire) };
    tsch_iter_t sint32_min_input = TSCH_ITER_INIT( sint32_min_blob );
    sint32_min_value = 0;
    test( tsch_iter_next( &sint32_min_input ) && tsch_iter_read( &sint32_min_input, &sint32_min_value ) && (sint32_min_value == INT32_MIN),
        LINE("fixed five-byte SINT32 minimum must decode exactly") );
    tsch_iter_reset( &wide );
    u64 = 0;
    test( tsch_iter_next( &wide ) && tsch_iter_read( &wide, &u64 ) && (u64 == UINT64_MAX),
        LINE("UINT64 TV read failed") );
    s64 = 0;
    test( tsch_iter_next( &wide ) && tsch_iter_read( &wide, &s64 ) && (s64 == INT64_MIN),
        LINE("SINT64 TV read failed") );

    uint8_t unterminated_root[] = { 0x05, 0x2a };
    tsch_blob_t bounded_blob = { .buf = unterminated_root, .len = sizeof(unterminated_root) };
    tsch_iter_t bounded = TSCH_ITER_INIT( bounded_blob );
    u8 = 0;
    test( tsch_iter_next( &bounded ) && tsch_iter_read( &bounded, &u8 ) && (u8 == 42),
        LINE("bounded root TV failed") );
    test( !tsch_iter_next( &bounded ) && !tsch_iter_is_ok( &bounded ) && !tsch_iter_is_end( &bounded ),
        LINE("root blob boundary must be handled by the application") );

    uint8_t bounded_scope_storage[] = { 0x07, 0x00, 0x00 };
    tsch_blob_t bounded_scope_blob = { .buf = bounded_scope_storage, .len = sizeof(bounded_scope_storage) };
    tsch_iter_t bounded_scope_parent = TSCH_ITER_INIT( bounded_scope_blob );
    tsch_iter_t bounded_scope_child;
    test( tsch_iter_next( &bounded_scope_parent ) && (bounded_scope_parent.tag == 1) && (bounded_scope_parent.lc == 3), LINE("bounded root TC failed") );
    test( tsch_iter_enter_scope( &bounded_scope_child, &bounded_scope_parent ) && (bounded_scope_child.blob.len == 1), LINE("input child must exclude its parent TE") );
    test( !tsch_iter_next( &bounded_scope_child ) && tsch_iter_is_end( &bounded_scope_child ), LINE("input scope boundary TE missing") );

    uint8_t truncated_tv[] = { 0x05, 0x80 };
    uint8_t truncated_tv_before[sizeof(truncated_tv)];
    memcpy( truncated_tv_before, truncated_tv, sizeof(truncated_tv) );
    tsch_blob_t truncated_tv_blob = { .buf = truncated_tv, .len = sizeof(truncated_tv) };
    tsch_iter_t malformed = TSCH_ITER_INIT( truncated_tv_blob );
    test( !tsch_iter_next( &malformed ) && !tsch_iter_is_ok( &malformed ),
        LINE("unterminated TV must invalidate the iterator") );
    test( memcmp( truncated_tv, truncated_tv_before, sizeof(truncated_tv) ) == 0,
        LINE("malformed TV decoding must not modify input") );

    uint8_t truncated_tlv[] = { 0x06, 0x03, 0xaa };
    uint8_t truncated_tlv_before[sizeof(truncated_tlv)];
    memcpy( truncated_tlv_before, truncated_tlv, sizeof(truncated_tlv) );
    tsch_blob_t truncated_tlv_blob = { .buf = truncated_tlv, .len = sizeof(truncated_tlv) };
    malformed = (tsch_iter_t)TSCH_ITER_INIT( truncated_tlv_blob );
    test( !tsch_iter_next( &malformed ) && !tsch_iter_is_ok( &malformed ),
        LINE("truncated TLV value must invalidate the iterator") );
    test( memcmp( truncated_tlv, truncated_tlv_before, sizeof(truncated_tlv) ) == 0,
        LINE("malformed TLV decoding must not modify input") );

    uint8_t truncated_tc[] = { 0x07, 0x05, 0x01 };
    uint8_t truncated_tc_before[sizeof(truncated_tc)];
    memcpy( truncated_tc_before, truncated_tc, sizeof(truncated_tc) );
    tsch_blob_t truncated_tc_blob = { .buf = truncated_tc, .len = sizeof(truncated_tc) };
    malformed = (tsch_iter_t)TSCH_ITER_INIT( truncated_tc_blob );
    test( tsch_iter_next( &malformed ) && malformed.lc == 3, LINE("truncated TC header must decode") );
    test( !tsch_iter_next( &malformed ) && !tsch_iter_is_ok( &malformed ),
        LINE("TC without TE must invalidate the iterator") );
    test( memcmp( truncated_tc, truncated_tc_before, sizeof(truncated_tc) ) == 0,
        LINE("malformed TC decoding must not modify input") );

    uint8_t tc_at_boundary[] = { 0x07 };
    tsch_blob_t tc_at_boundary_blob = { .buf = tc_at_boundary, .len = sizeof(tc_at_boundary) };
    malformed = (tsch_iter_t)TSCH_ITER_INIT( tc_at_boundary_blob );
    test( tsch_iter_next( &malformed ) && malformed.lc == 3, LINE("TC header at boundary must decode") );
    tsch_iter_t missing_scope;
    test( !tsch_iter_enter_scope( &missing_scope, &malformed ),
        LINE("scope entry must require readable or writable child storage") );

    uint8_t detached_storage[3] = { 0, 0xa5, 0 };
    tsch_blob_t detached_blob = { .buf = detached_storage, .len = sizeof(detached_storage) };
    tsch_iter_t detached;
    test( tsch_iter_init_output( &detached, detached_blob ) == &detached, LINE("detached output initialization failed") );
    test( !tsch_iter_next( &detached ) && tsch_iter_write_end( &detached, NULL ),
        LINE("scope close without retained parent failed") );
    test( !tsch_iter_is_ok( &detached ) && detached_storage[1] == 0,
        LINE("standalone scope close must invalidate child and supply parent TE") );

    uint8_t status_storage[32] = { 0 };
    tsch_blob_t status_blob = { .buf = status_storage, .len = sizeof(status_storage) };
    tsch_iter_t status_iter;
    test( tsch_iter_init_output( &status_iter, status_blob ) == &status_iter && !tsch_iter_next( &status_iter ), LINE("status output initialization failed") );
    test( tsch_iter_write_uint( &status_iter, 1, 300 ) && tsch_iter_write_sint( &status_iter, 2, -129 ), LINE("status input creation failed") );
    tsch_iter_reset( &status_iter );
    uint8_t clamped_uint = 0;
    test( tsch_iter_next( &status_iter ) && !tsch_iter_read( &status_iter, &clamped_uint ) && (clamped_uint == UINT8_MAX) && (status_iter.status == TSCH_ITER_CLAMP_MAX), LINE("raw UINT clamp status failed") );
    int8_t clamped_sint = 0;
    test( tsch_iter_next( &status_iter ) && !tsch_iter_read( &status_iter, &clamped_sint ) && (clamped_sint == INT8_MIN) && ((status_iter.status & (TSCH_ITER_CLAMP_MIN | TSCH_ITER_CLAMP_MAX)) == (TSCH_ITER_CLAMP_MIN | TSCH_ITER_CLAMP_MAX)), LINE("raw SINT clamp status must accumulate") );
    test( tsch_iter_reset_status( &status_iter ) == &status_iter && (status_iter.status == TSCH_ITER_OK), LINE("status reset must preserve position and clear diagnostics") );
    test( !tsch_iter_next( &status_iter ) && tsch_iter_is_end( &status_iter ), LINE("status iterator TE missing") );
    clamped_uint = 42;
    test( !tsch_iter_read( &status_iter, &clamped_uint ) && (clamped_uint == 42) && (status_iter.status == TSCH_ITER_MISSING), LINE("missing raw value must preserve destination") );

    uint8_t malformed_read_storage[] = { 0x04, 0x00 };
    tsch_blob_t malformed_read_blob = { .buf = malformed_read_storage, .len = sizeof(malformed_read_storage) };
    status_iter = (tsch_iter_t)TSCH_ITER_INIT( malformed_read_blob );
    clamped_uint = 42;
    test( tsch_iter_next( &status_iter ) && !tsch_iter_read( &status_iter, &clamped_uint ) && (clamped_uint == 42) && (status_iter.status == TSCH_ITER_MALFORMED), LINE("malformed raw value must preserve destination") );

    uint8_t tl_message[] = { 0x01, 0x02, 0x05, 0x2a, 0x08, 0x00 };
    tsch_blob_t tl_blob = { .buf = tl_message, .len = sizeof(tl_message) };
    tsch_iter_t tl_iter = TSCH_ITER_INIT( tl_blob );
    tsch_size_t tl_length = 99;
    test( tsch_iter_next( &tl_iter ) && tsch_iter_is_tl( &tl_iter ), LINE("TL control was not recognized") );
    test( tsch_iter_read_tl( &tl_iter, &tl_length ) && (tl_length == 2), LINE("TL length read failed") );
    test( tsch_iter_validate_tl( &tl_iter ), LINE("valid TL item boundary was rejected") );
    tsch_iter_t skipped_tl = tl_iter;
    test( tsch_iter_skip_tl( &skipped_tl ) && tsch_iter_next( &skipped_tl ) && (skipped_tl.tag == 2) && (skipped_tl.lc == 0), LINE("trusted TL skip failed") );
    test( tsch_iter_next( &tl_iter ) && (tl_iter.tag == 1) && tsch_iter_next( &tl_iter ) && (tl_iter.tag == 2), LINE("safe sequential TL traversal failed") );
    tsch_iter_t tl_lookup = TSCH_ITER_INIT( tl_blob );
    test( tsch_iter_go_to_tag( &tl_lookup, 2 ) && (tl_lookup.lc == 0), LINE("raw lookup across TL failed") );

    uint8_t nested_tl_message[] = { 0x01, 0x04, 0x07, 0x05, 0x2a, 0x00, 0x08, 0x00 };
    tsch_blob_t nested_tl_blob = { .buf = nested_tl_message, .len = sizeof(nested_tl_message) };
    tl_iter = (tsch_iter_t)TSCH_ITER_INIT( nested_tl_blob );
    test( tsch_iter_next( &tl_iter ) && tsch_iter_validate_tl( &tl_iter ), LINE("TL must accept a complete nested TC") );
    nested_tl_message[1] = 1;
    tl_iter = (tsch_iter_t)TSCH_ITER_INIT( nested_tl_blob );
    test( tsch_iter_next( &tl_iter ) && !tsch_iter_validate_tl( &tl_iter ), LINE("TL must reject a destination inside a nested TC") );

    uint8_t tl_scope_message[] = { 0x07, 0x01, 0x02, 0x05, 0x2a, 0x00, 0x08, 0x00 };
    tsch_blob_t tl_scope_blob = { .buf = tl_scope_message, .len = sizeof(tl_scope_message) };
    tsch_iter_t safe_scope = TSCH_ITER_INIT( tl_scope_blob );
    test( (safe_scope.trust_tl == 0) && tsch_iter_next( &safe_scope ) && (safe_scope.lc == 3) && tsch_iter_next( &safe_scope ) && (safe_scope.tag == 2), LINE("default iterator must scan past TL-covered TC contents") );
    tsch_iter_t trusted_scope = TSCH_ITER_INIT( tl_scope_blob );
    test( (tsch_iter_trust_tl( NULL ) == NULL) && (tsch_iter_trust_tl( &trusted_scope ) == &trusted_scope) && (trusted_scope.trust_tl == 1), LINE("explicit TL trust must enable the iterator bit") );
    test( tsch_iter_next( &trusted_scope ) && (trusted_scope.lc == 3), LINE("trusted iterator must expose the TC") );
    tsch_iter_t trusted_child;
    test( tsch_iter_enter_scope( &trusted_child, &trusted_scope ) && (trusted_child.trust_tl == 1) && (tsch_iter_reset( &trusted_child ) == &trusted_child) && (trusted_child.trust_tl == 1), LINE("child scope and reset must retain TL trust") );
    test( tsch_iter_next( &trusted_child ) && tsch_iter_is_tl( &trusted_child ) && tsch_iter_validate_tl( &trusted_child ), LINE("trusted child must expose and validate its TL") );
    test( tsch_iter_next( &trusted_scope ) && (trusted_scope.tag == 2) && (trusted_scope.lc == 0), LINE("trusted iterator must jump over TL-covered TC contents") );

    uint8_t malformed_tl_scope_message[] = { 0x07, 0x01, 0x02, 0x05, 0x80, 0x00, 0x08, 0x00 };
    tsch_blob_t malformed_tl_scope_blob = { .buf = malformed_tl_scope_message, .len = sizeof(malformed_tl_scope_message) };
    safe_scope = (tsch_iter_t)TSCH_ITER_INIT( malformed_tl_scope_blob );
    test( tsch_iter_next( &safe_scope ) && !tsch_iter_next( &safe_scope ) && !tsch_iter_is_ok( &safe_scope ), LINE("safe iterator must reject malformed TL-covered TC contents") );
    trusted_scope = (tsch_iter_t)TSCH_ITER_INIT( malformed_tl_scope_blob );
    test( (tsch_iter_trust_tl( &trusted_scope ) != NULL) && tsch_iter_next( &trusted_scope ) && tsch_iter_next( &trusted_scope ) && (trusted_scope.tag == 2), LINE("trusted iterator must skip TL-covered bytes without parsing them") );

    uint8_t invalid_outer_tl_message[] = { 0x01, 0x06, 0x07, 0x01, 0x02, 0x05, 0x80, 0x00, 0x08, 0x00 };
    tsch_blob_t invalid_outer_tl_blob = { .buf = invalid_outer_tl_message, .len = sizeof(invalid_outer_tl_message) };
    tl_iter = (tsch_iter_t)TSCH_ITER_INIT( invalid_outer_tl_blob );
    test( (tsch_iter_trust_tl( &tl_iter ) != NULL) && tsch_iter_next( &tl_iter ) && !tsch_iter_validate_tl( &tl_iter ), LINE("TL validation must ignore the iterator's trust setting") );

    uint8_t oversized_tl_scope_message[] = { 0x07, 0x01, 0x7f, 0x00, 0x08, 0x00 };
    tsch_blob_t oversized_tl_scope_blob = { .buf = oversized_tl_scope_message, .len = sizeof(oversized_tl_scope_message) };
    trusted_scope = (tsch_iter_t)TSCH_ITER_INIT( oversized_tl_scope_blob );
    test( (tsch_iter_trust_tl( &trusted_scope ) != NULL) && tsch_iter_next( &trusted_scope ) && !tsch_iter_next( &trusted_scope ) && !tsch_iter_is_ok( &trusted_scope ), LINE("trusted TL jump must reject lengths beyond the buffer") );

    uint8_t tl_output_storage[16] = { 0 };
    tsch_blob_t tl_output_blob = { .buf = tl_output_storage, .len = sizeof(tl_output_storage) };
    tsch_iter_t tl_output;
    test( tsch_iter_init_output( &tl_output, tl_output_blob ) == &tl_output && !tsch_iter_next( &tl_output ), LINE("TL output initialization failed") );
    test( tsch_iter_write_tl( &tl_output, 2), LINE("canonical TL write failed") );
    test( tsch_iter_write_flag( &tl_output, 2), LINE("write after TL failed") );
    HEXCOMP( tl_output_storage, "01 02 08 00", LINE("canonical TL bytes are incorrect") );

    memset( tl_output_storage, 0, sizeof(tl_output_storage) );
    test( tsch_iter_init_output( &tl_output, tl_output_blob ) == &tl_output && !tsch_iter_next( &tl_output ), LINE("reserved TL output initialization failed") );
    tsch_blob_t reservation = { 0 };
    test( tsch_iter_reserve_tl( &tl_output, 3, &reservation), LINE("fixed-width TL reservation failed") );
    HEXCOMP( tl_output_storage, "01 80 80 00 00", LINE("fixed-width TL reservation bytes are incorrect") );
    test( tsch_tl_patch( reservation, 300), LINE("fixed-width TL patch failed") );
    HEXCOMP( tl_output_storage, "01 ac 82 00 00", LINE("fixed-width TL patch bytes are incorrect") );
    uint8_t reservation_before[3];
    memcpy( reservation_before, reservation.buf, sizeof(reservation_before) );
    tsch_blob_t malformed_reservation = reservation;
    malformed_reservation.len = 2;
    test( !tsch_tl_patch( malformed_reservation, 1), LINE("malformed fixed-width TL reservation must fail") );
    test( memcmp( reservation_before, reservation.buf, sizeof(reservation_before) ) == 0, LINE("failed TL patch must preserve reservation") );

    uint8_t clean_tl_storage[8] = { 0 };
    tsch_blob_t clean_tl_blob = { .buf = clean_tl_storage, .len = sizeof(clean_tl_storage) };
    tsch_iter_t clean_tl;
    test( (tsch_iter_init_output( &clean_tl, clean_tl_blob ) != NULL) && tsch_iter_reserve_tl( &clean_tl, 2, &reservation ), LINE("TL reservation from a clean output iterator failed") );
    test( (reservation.buf == clean_tl_storage + 1) && (reservation.len == 2) && tsch_iter_is_end( &clean_tl ), LINE("clean TL reservation returned the wrong slice or iterator position") );
    HEXCOMP( clean_tl_storage, "01 80 00 00", LINE("clean TL reservation bytes are incorrect") );

    uint8_t short_tl_storage[] = { 0, 0xa5, 0x5a, 0x69 };
    tsch_blob_t short_tl_blob = { .buf = short_tl_storage, .len = sizeof(short_tl_storage) };
    tsch_iter_t short_tl;
    test( (tsch_iter_init_output( &short_tl, short_tl_blob ) != NULL) && !tsch_iter_reserve_tl( &short_tl, 3, &reservation ), LINE("oversized TL reservation must fail") );
    test( (reservation.buf == NULL) && (reservation.len == 0) && tsch_iter_is_clean( &short_tl ), LINE("failed TL reservation must clear its slice and preserve iterator state") );
    HEXCOMP( short_tl_storage, "00 a5 5a 69", LINE("failed TL reservation modified the buffer") );

    return true;
}
