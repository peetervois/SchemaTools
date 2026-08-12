

#include "testmain.h"
#include "../src/tschema_codec.h"


static uint8_t testbuf_1[100];



bool test_buf( void )
{
    tsch_blob_t testblob_1 = { .buf = testbuf_1, .len = sizeof(testbuf_1) };
    tsch_iter_t iterini = TSCH_ITER_INIT( testblob_1 );
    char errorbuf[500];   // temporary error message

    tsch_format_buf( &testblob_1 );

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing of writing u32 with 1 byte tag and 1 byte length. \n");
        uint32_t valu32 = 0x12345678;
        uint8_t expect[] = { 0x0a, 0x04, 0x78, 0x56, 0x34, 0x12 };

        tsch_size_t rv = 0;
        test( !tsch_iter_next( &iter ), LINE("going to eof must return false") );
        rv = tsch_iter_write( &iter, 2, &valu32 );
        test( rv == 4, LINE(" 4 bytes must have been written ") );

        BINCOMP( testbuf_1, expect, LINE("written binary is not right") );

        valu32 = 0x12345678;
        uint8_t expect_0[] = { 0b11000110, 0b10001000, 0b00010001, 0x04, 0x78, 0x56, 0x34, 0x12 };

        printf(" --- Testing of advancing the iterator to write next value\n");
        test( !tsch_iter_next( &iter ), LINE("going to eof must return false") );

        printf(" --- Testing of writin 3byte length of tag \n");
        rv = tsch_iter_write( &iter, 0x11111, &valu32 );
        test( rv == 4, LINE(" 4 bytes must have been written ") );
        BINCOMP( testbuf_1 +6, expect_0, LINE("written binary is not right") );

        printf(" --- Testing that overwriting is rejected \n");
        valu32 = 0x87654321;
        rv = tsch_iter_write( &iter, 0x11111, &valu32 );
        test( rv == 0, LINE("overwriting must fail") );
        BINCOMP( testbuf_1 +6, expect_0, LINE("failed overwrite must leave the item unchanged") );
        test( ! tsch_iter_is_null( &iter ), LINE("is_null must return false when something is not nullified ") );


        printf(" --- Testing nullification of the value\n");
        rv = tsch_iter_write( &iter, 0x11111, (bool*)NULL );
        test( rv == 0, LINE("resizing an existing item must fail") );
        BINCOMP( testbuf_1 +6, expect_0, LINE("failed resize must leave the item unchanged") );

        printf(" --- Testing the is_null method \n");
        test( !tsch_iter_is_null( &iter ), LINE("failed resize must not nullify the item") );
    }

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing of advancing into EOF. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        test( tsch_iter_is_complete(&iter), LINE("the iter shall be complete on top of EOF. ") );
        test( tsch_iter_is_eof( &iter ), LINE("the item shall point to EOF ") );
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        test( tsch_iter_is_complete(&iter), LINE("the iter shall be complete on top of EOF. ") );
        test( tsch_iter_is_eof( &iter ), LINE("the item shall point to EOF ") );
    }


    {
        tsch_iter_t iter;
        iter.blob.len = 0;

        printf(" --- Testing start over and runtime initiating the iter \n");
        tsch_iter_init( &iter, testblob_1 );
        test( tsch_iter_is_ok(&iter), LINE("Initiation of iter went wrong") );

        printf(" --- Testing of decoding to end of buffer \n" );
        test( ! tsch_iter_go_to_tag(&iter, 333), LINE("the tag 333 was found but we shall not have it. ") );

    }

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing writing of the boolean. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        bool val = false;
        test( tsch_iter_write( &iter, 22, (bool*)NULL ), LINE("writing bool failed") );
        test( (iter.next - iter.idx) == 1, LINE("must have been writing only one byte") );
        test( tsch_iter_read( &iter, &val ), LINE("reading bool failed") );
        test( val == true, LINE("the readout is not true") );
        test( !tsch_iter_write( &iter, 22, &val ), LINE("overwriting tag-only true must fail") );
        val = false;
        test( !tsch_iter_write( &iter, 22, &val ), LINE("resizing tag-only true to false must fail") );
        test( tsch_iter_read( &iter, &val ), LINE("reading bool failed") );
        test( val == true, LINE("failed overwrite must leave the value unchanged") );
    }

    {
        tsch_iter_t iter = iterini;
        printf(" --- Iterating the buffer one by one at the same scope (root scope). \n");
        test( tsch_iter_next(&iter), LINE("Iterating must have passed") );
        test( iter.tag == 2, LINE("incorrect tag was read out") );
        test( tsch_iter_next(&iter), LINE("Iterating must have passed") );
        test( iter.tag == 0x11111, LINE("incorrect tag was read out") );
        test( tsch_iter_next(&iter), LINE("Iterating must have passed") );
        test( iter.tag == 22, LINE("incorrect tag was read out") );
        test( ! tsch_iter_next(&iter), LINE("Iterating must have failed") );
        test( iter.tag == 1, LINE("incorrect tag was read out") );
        test( ! tsch_iter_next(&iter), LINE("Iterating must have passed") );
        test( iter.tag == 1, LINE("incorrect tag was read out") );
        test( tsch_iter_is_eof( &iter ), LINE("iter must point to EOF.") );
    }

    {
        tsch_iter_t iter = iterini;
        printf(" --- Iterating the buffer to the item at the same scope (root scope). \n");
        test( tsch_iter_go_to_tag(&iter, 2), LINE("Iterating must have passed") );
        test( iter.tag == 2, LINE("incorrect tag was read out") );
        iter = iterini;
        test( tsch_iter_go_to_tag(&iter, 0x11111), LINE("Iterating must have passed") );
        test( iter.tag == 0x11111, LINE("incorrect tag was read out") );
        iter = iterini;
        test( ! tsch_iter_go_to_tag(&iter,33), LINE("Iterating must have failed") );
        test( iter.tag == 1, LINE("incorrect tag was read out") );
        test( ! tsch_iter_go_to_tag(&iter,2), LINE("Iterating must have passed") );
        test( iter.tag == 1, LINE("incorrect tag was read out") );
        test( tsch_iter_is_eof( &iter ), LINE("iter must point to EOF.") );

    }

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing writing of the multibyte boolean. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        bool val = false;
        test( tsch_iter_write( &iter, 22, &val ), LINE("writing bool failed") );
        test( (iter.next - iter.idx) == 3, LINE("must have been writing 3 bytes") );
        test( tsch_iter_read( &iter, &val ), LINE("reading bool failed") );
        test( val == false, LINE("the readout is not false") );
        val = true;
        test( !tsch_iter_write( &iter, 22, &val ), LINE("overwriting false with true must fail") );
        test( tsch_iter_read( &iter, &val ), LINE("reading bool failed") );
        test( val == false, LINE("failed overwrite must leave the value unchanged") );
    }

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing writing of typX. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );

        uint16_t val = 27;
        test( tsch_iter_write( &iter, 35, &val), LINE("writing UINT-16 failed") );
        test( (iter.next - iter.idx) == 5, LINE("must have been writing 5 bytes") );
        test( iter.blob.buf[iter.next] == 7, LINE("EOF must have been pushed.") );
        test( tsch_iter_vlen( &iter) == 2, LINE("the tsch_iter_vlen result is wrong") );
        test( tsch_iter_read( &iter, &val ), LINE("reading UINT-16 failed") );
        test( val == 27, LINE("the read out value is wrong") );
        val = 28;
        test( !tsch_iter_write( &iter,36, &val ), LINE("writing over with another tag must fail") );
        test( tsch_iter_read( &iter, &val ), LINE("reading UINT-16 failed") );
        test( val == 27, LINE("the read out value is wrong") );
        uint32_t val32 = 29;
        test( !tsch_iter_write( &iter,35, &val32 ), LINE("writing over with another value length must fail") );
        test( tsch_iter_read( &iter, &val ), LINE("reading UINT-32 failed") );
        test( val == 27, LINE("the read out value is wrong") );
        uint8_t val8 = 30;
        test( !tsch_iter_write( &iter,35, &val8 ), LINE("writing over with another value length must fail") );
        test( tsch_iter_read( &iter, &val ), LINE("reading UINT-16 failed") );
        test( val == 27, LINE("the read out value is wrong") );

        test( !tsch_iter_next( &iter), LINE("decode next must have return false because of EOF") );
        test( tsch_iter_write_typX( &iter,40,NULL,9 ) == 9, LINE("writing 9 filled bytes did not succeed quite") );

        uint8_t blob_buf_1[20];
        tsch_blob_t blob_1 = { .buf = blob_buf_1, .len = sizeof(blob_buf_1) };
        test( tsch_iter_read( &iter, &blob_1) == 9, LINE("reading 9 filled bytes did not succeed quite") );
        test( tsch_iter_write( &iter, 40, &blob_1) == 0, LINE("resizing an existing blob must fail") );
        test( !tsch_iter_next( &iter ), LINE("advancing to eof must return false") );
        test( tsch_iter_write( &iter, 40, &blob_1) == 20, LINE("writing blob failed") );
        test( !tsch_iter_next( &iter ), LINE("advancing to eof must return false") );
        test( tsch_iter_write( &iter, 40, (tsch_blob_t*)NULL ) == 0, LINE("writing null blob must fail, use bool instead") ); // FIXME:

        printf(" --- Testing of writing UTF8 \n" );
        test( !tsch_iter_next( &iter ), LINE("advancing to eof must return false") );
        test( tsch_iter_write( &iter, 41, "The utf8 äöüš"), LINE("writing of utf8 failed") );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a6,01,11,54,68,65,20,75,74,66,38,20,c3,a4,c3,b6,c3,bc,c5,a1,07",
            LINE("different message") );
        iter = iterini;
        test( tsch_iter_go_to_tag( &iter, 40), LINE("finding blob first item failed") );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a2,01,09,00,00,00,00,00,00,00,00,00",
            LINE("different message") );
        test( tsch_iter_go_to_tag( &iter, 40), LINE("finding blob second item failed") );
        //printhex( ">", iter.idx, iter.next );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a2,01,14,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00",
            LINE("different message") );
        test( tsch_iter_vlen( &iter ) == 20, LINE("the length of the item is wrong") );
        //printhex( ">", iter.idx, iter.next );
        test( !tsch_iter_write( &iter, 40, "äöüš second"), "resizing blob with UTF8 must fail" );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a2,01,14,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00",
            LINE("different message") );
        test( !tsch_iter_write_typX( &iter, 40, NULL, iter.vlen), LINE("overwriting with zeroes must fail") );
        //printhex( ">", iter.idx, iter.next );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a2,01,14,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00",
            LINE("different message") );
        test( !tsch_iter_write( &iter, 40, NULL), LINE("overwriting with zeroes must fail") );
        //printhex( ">", iter.idx, iter.next );
        HEXCOMP( &iter.blob.buf[iter.idx],
            "a2,01,14,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00",
            LINE("different message") );

    }

    {
        tsch_iter_t iter = iterini;

        printf(" --- Testing writing of typX null. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        test( tsch_iter_write( &iter, 32, NULL), LINE("writing null failed") );
        test( (iter.next - iter.idx) == 2, LINE("must have been writing 2 bytes") );
        test( tsch_iter_is_null( &iter), LINE("iter must be as null") );
        test( tsch_iter_vlen(&iter) == 0, LINE("iter value len must be 0") );
        test( ! tsch_iter_next( &iter), LINE("iterating to EOC must fail") );
        test( tsch_iter_vlen(&iter) == 0, LINE("iter at EOF vlen must be 0") );

    }

    {
        tsch_iter_t iter = iterini;
        uint32_t val = 10;

        printf(" --- Testing writing of scoped data. \n");
        test( tsch_iter_exit_scope(&iter), LINE("tsch_decode_to_eoscope must return true on EOF.") );
        test( tsch_iter_write_scope(&iter, 100), LINE("writing of scope failed") );
        test( tsch_iter_enter_scope(&iter), LINE("entering to the scope failed") );
        test( !tsch_iter_next(&iter), LINE("advancing to eof must return false") );
        test( tsch_iter_write(&iter, 1, &val), LINE("writing value failed") );
        test( !tsch_iter_next(&iter), LINE("advancing to eof must return false") );
        test( tsch_iter_write_end(&iter), LINE("writing end failed") );
        test( !tsch_iter_next(&iter), LINE("advancing to next must returng false and stay to end") );
        test( tsch_iter_is_end(&iter), LINE("iter must stay to the end") );
        test( !tsch_iter_is_eof(&iter), LINE("iter must not be eof but end") );
        test( iter.blob.buf[iter.next] == 7, LINE("the eof must have been pushed into message") );
        test( tsch_iter_exit_scope(&iter), LINE("exiting the scope failed") );
        test( !tsch_iter_next(&iter), LINE("advancing to eof must return false") );
        test( tsch_iter_is_eof(&iter), LINE("iter must be eof now") );
        test( tsch_iter_write(&iter, 101, &val), LINE("writing value failed") );

        iter = iterini;
        test( tsch_iter_go_to_tag( &iter, 100), LINE("finding tag 100 failed") );
        test( tsch_iter_enter_scope( &iter ), LINE("entering into scope failed") );
        test( tsch_iter_go_to_tag( &iter, 1), LINE("finding tag 100/1 failed") );
        test( tsch_iter_exit_scope( &iter ), LINE("finding end failed") );
        test( iter.blob.buf[iter.idx] != 0x03, LINE("iter must not be at the END tag") );
        test( tsch_iter_next(&iter), LINE("advancing to next failed") );
        test( iter.tag == 101, LINE("the tag after the scope must be now") );
        test( !tsch_iter_next(&iter), LINE("advancing to odf must return false") );
        test( tsch_iter_write( &iter, 2, "a") > 0, LINE("writing string tag failed") );
        test( !tsch_iter_next(&iter), LINE("advancing to eof must return false") );
        test( ! tsch_iter_write_scope(&iter, 3), LINE("FIXME: writing of scope at the end of buffer must fail") );

        iter = iterini;
        test( tsch_iter_go_to_tag( &iter, 100), LINE("finding tag 100 failed") );
        test( tsch_iter_enter_scope(&iter), LINE("entering into scope failed") );
        test( ! tsch_iter_go_to_tag( &iter, 2), LINE("finding tag 100/2 must fail") );

        iter = iterini;
        test( tsch_iter_go_to_tag( &iter, 100), LINE("finding tag 100 failed") );
        test( tsch_iter_enter_scope(&iter), LINE("entering into scope failed") );
        while( tsch_iter_next( &iter ) ) { }
        test( tsch_iter_is_end( &iter ), LINE("the iterator must stop at the end of scope") );
        test( tsch_iter_exit_scope(&iter), LINE("decoding to eoscope failed") );
    }

    {
        printf(" --- Testing over the edge decoding. \n");
        uint8_t buf[] = {0b1010,20,0,0,0,};
        tsch_blob_t blob = { .buf = buf, .len = sizeof(buf) };
        tsch_iter_t iter = TSCH_ITER_INIT( blob );
        test( ! tsch_iter_next(&iter), LINE("over the edge decode next failed") );

    }

    {
        printf(" --- Testing append rollback when the item does not fit. \n");
        uint8_t buf[6] = { 0x07, 1, 2, 3, 4, 5 };
        uint8_t expected[6];
        memcpy( expected, buf, sizeof(buf) );
        tsch_blob_t blob = { .buf = buf, .len = sizeof(buf) };
        tsch_iter_t iter = TSCH_ITER_INIT( blob );
        test( !tsch_iter_next( &iter ), LINE("iterator must stop at end of message") );
        tsch_iter_t before = iter;
        uint32_t value = 42;
        test( !tsch_iter_write( &iter, 2, &value ), LINE("oversized append must fail") );
        test( memcmp( buf, expected, sizeof(buf) ) == 0, LINE("failed append must not change the buffer") );
        test( memcmp( &iter, &before, sizeof(iter) ) == 0, LINE("failed append must restore iterator state") );
    }

    {
        tsch_iter_t iter = iterini;
        iterini = iter; // to avoid compiler warning

#if 0 // Testing of linking failure
        char mem[10];
        tsch_iter_read( &iter, mem );
#endif

    }

    return true;
}
