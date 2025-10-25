#include "testmain.h"
#include "../src/tschema_codec.h"
#include "tschema_device_info_schema.h"

#define CONCAT_IMPL( x, y ) x##y
#define MACRO_CONCAT( x, y ) CONCAT_IMPL( x, y )

typedef uint32_t tsch_size_t;

typedef union
{
    tsch_size_t bf;                                     ///< full field of the VLUINT
    struct
    {
        tsch_size_t lc:2;                               ///< LC field of the TLV packing
        tsch_size_t value:((sizeof(tsch_size_t)*8)-2);  ///< value of the tag
    };
}
tsch_taglc_t;

#define TSCH_TAG_LC(def)    ((def) & 3)
#define TSCH_TAG_VALUE(def) ((def) >> 2)

typedef struct
{
    uint8_t *data;

    tsch_size_t len;
}
tsch_buf_t;


typedef struct tsch_compound_reader_context_s
{
    /**
     *  state of the reader
     */
    enum {
        TSCH_READ_STATE_INIT = 0,       ///< initial state of beginning to read TLV
        TSCH_READ_STATE_FAULT,          ///< the state has entered into fault from handlers
        TSCH_READ_STATE_TAG,            ///< reading the tag field
        TSCH_READ_STATE_LENGTH,         ///< reading the length field
        TSCH_READ_STATE_HANDLE_BEGIN,   ///< calling the handler of tag first time
        TSCH_READ_STATE_HANDLING,       ///< calling the handler of tag sequential times
        TSCH_READ_STATE_DELETE,         ///< FIXME: how to call the reader outside to free its resources?
        TSCH_READ_STATE_DONE            ///< handling of the compound found EOC
    } state;

    /**
     * the read out tag
     */
    tsch_taglc_t tag;

    /**
     * the read out length field
     */
    uint64_t len;

    union
    {
        /**
         * context specific field:
         *
         * TSCH_READ_STATE_HANDLE_BEGIN
         * contains number of significant bits stored into length field
         */
        tsch_size_t number_of_bits;

        /**
         * TSCH_READ_STATE_HANDLING
         * re-purposed for handling the tag value field, like filling string field
         */
        tsch_size_t index;

        /**
         * TSCH_READ_STATE_HANDLING
         * must be set when needed. It is responsibility of handler to free memory resources.
         */
        struct tsch_compound_reader_context_s *sub_context;
    };
}
tsch_compound_reader_context_t;

/**
 * Type for handler return value. It is bit field
 *
 * [0:N-3] - unsigned counter of handled bytes from buffer
 * [N-3:N-1] - special status code: repeat, skip, fault
 *
 * the values are addable, add until the result contains special status bits, then handle special.
 */
typedef tsch_size_t tsch_handler_rv_t;

#define TSCH_READ_HANDLER_RV_MASK     ((tsch_handler_rv_t)3 << (sizeof(tsch_handler_rv_t)*8-3))
#define TSCH_READ_HANDLER_RV_ERASE(rv) do { rv &= ~TSCH_READ_HANDLER_RV_MASK; } while(0)

/**
 * Handler wants to be recalled because it was unable to complete its operation.
 */
#define TSCH_READ_HANDLER_RV_REPEAT    ((tsch_handler_rv_t)1 << (sizeof(tsch_handler_rv_t)*8-3))
#define TSCH_READ_IS_REPEAT(rv) (((rv) & TSCH_READ_HANDLER_RV_MASK) == TSCH_READ_HANDLER_RV_REPEAT)

/**
 * Handler informs caller that the current TLV element parsing is done.
 */
#define TSCH_READ_HANDLER_RV_DONE      ((tsch_handler_rv_t)2 << (sizeof(tsch_handler_rv_t)*8-3))
#define TSCH_READ_IS_DONE(rv) (((rv) & TSCH_READ_HANDLER_RV_MASK) == TSCH_READ_HANDLER_RV_DONE)

/**
 * Handler informs caller that it encountered fault and TLV parsing is broken.
 */
#define TSCH_READ_HANDLER_RV_FAULT     ((tsch_handler_rv_t)3 << (sizeof(tsch_handler_rv_t)*8-3))
#define TSCH_READ_IS_FAULT(rv) (((rv) & TSCH_READ_HANDLER_RV_MASK) == TSCH_READ_HANDLER_RV_FAULT)


typedef tsch_handler_rv_t (*tsch_read_handler_t)(tsch_buf_t *value);
tsch_handler_rv_t tsch_read_compound( tsch_compound_reader_context_t *ctxt, tsch_buf_t *message, tsch_read_handler_t handler);

#define TSCH_PARSE_COMPOUND(ctxt,message)\
	tsch_handler_rv_t ctxt##_handler(const tsch_buf_t);\
    return tsch_read_compound(ctxt,message,ctxt##_handler);\
    tsch_handler_rv_t ctxt##_handler(const tsch_buf_t value)

#define TSCH_FLAGS_BUF(name,maxitem)      uint16_t name[((maxitem)+15)>>4]
#define TSCH_IS_FLAG_VALID(array,item)    (sizeof(array) > ((item)>>3))
#define TSCH_SET_FLAG(array,item)         (TSCH_IS_FLAG_VALID(array,item) && ((uint16_t*)(array))[(item)>>4U] |= (1<<((item) & 15U)))
#define TSCH_IS_FLAG(array,item)          (TSCH_IS_FLAG_VALID(array,item) && ((((uint16_t*)(array))[(item)>>4U] & (1<<((item) & 15U))) != 0))
#define TSCH_CLEAR_FLAG(array,item)       (TSCH_IS_FLAG_VALID(array,item) && ((uint16_t*)(array))[(item)>>4U] &= ~(1<<((item) & 15U)))
#define TSCH_RESET_FLAGS(array)           (memset((array),0,sizeof(array)))

#define TSCH_ARE_ALL_FLAGS_SET(array, item...) ({int rv=1; tsch_size_t cmp[]={item};\
    for( int i=0; rv && (i<(sizeof(cmp)/sizeof(tsch_size_t)));i++){rv = TSCH_IS_FLAG(array,cmp[i]);}\
    rv;})

/**
 * Handle reading of unsigned integers, with size 1,2,4,8 bytes
 *
 * @arg valueptr - pointer to destination memory field
 * @arg size - number of bytes at destination
 * @arh buf - pointer to buffer containing input data
 *
 * @return number of bytes taken from buffer
 */
tsch_handler_rv_t tsch_read_handle_uint(void *valueptr, tsch_size_t size, tsch_buf_t *buf);
tsch_handler_rv_t tsch_read_handle_sint(void *valueptr, tsch_size_t size, tsch_buf_t *buf);
tsch_handler_rv_t tsch_read_handle_float(void *valueptr, tsch_size_t size, tsch_buf_t *buf);
tsch_handler_rv_t tsch_read_handle_bool(uint8_t *valueptr, tsch_buf_t *buf);
tsch_handler_rv_t tsch_read_handle_flag(uint8_t *valueptr);

/**
 * handle reading of blob
 *
 * @arg ctxt - the reader context
 * @arg blob - temporary buf type pointing to memory to start writing and len is amount that can be written
 * @arg buf - buffer from where to get slice of the blob
 *
 * @return number of bytes taken from buffer
 */
tsch_handler_rv_t tsch_read_handle_blob(tsch_compound_reader_context_t *ctxt, tsch_buf_t *blob, tsch_buf_t *buf);
tsch_handler_rv_t tsch_read_handle_utf8(tsch_compound_reader_context_t *ctxt, tsch_buf_t *utf8, tsch_buf_t *buf);


typedef struct
{
    TSCH_FLAGS_BUF(flags,TSCH_MAXTAG_DEVICE_INFO__info);

    /**
     *  generated commentaries here about what it is
     */
    uint32_t msglen;
    char *name;
    char *version;
    char *serial;
    char *vendor;
    char *schtxt;
    char *schurl;

    TSCH_VARI_DEVICE_INFO__info_schbin_t *schbin;

    slice_t name;
}
TSCH_CONS_DEVICE_INFO__info_t;


tsch_handler_rv_t read_TSCH_CONSTR_DEVICE_INFO__info(TSCH_CONS_DEVICE_INFO__info_t *datastruct,
        tsch_compound_reader_context_t *ctxt, tsch_buf_t *message)
{
    TSCH_PARSE_COMPOUND(ctxt, message)
    {
        tsch_handler_rv_t rv = 0;
        TSCH_SET_FLAG(datastruct->flags, ctxt->tag.value);

        switch (ctxt->tag.bf)
        {
        case TSCH_TAG_DEVICE_INFO__info_msglen:
            // the value->data points to decoded value, value->len is bytes containing significant bits
            rv += tsch_read_handle_uint(&datastruct->msglen, sizeof(datastruct->msglen), value);
            if (TSCH_READ_IS_DONE(rv))
            {
                // todo: report back our own msg length
            }
            break;

        case TSCH_TAG_DEVICE_INFO__info_name:
            rv += read_TSCH_CONSTR_DEVICE_INFO__info_slice(&datastruct->name, subctxt, message);
            if (TSCH_READ_IS_DONE(rv))
            {
                // do TODO: something special with the slice
                if (TSCH_ARE_ALL_FLAGS_SET(datastruct->flags, TSCH_TLC_DEVICE_INFO__info_slice_orig_UINT))
                {
                    // do something
                }
            }
            break;

        default:
            TSCH_FLAGS_BUF(required, 24);
            // unknown
            // TODO: skip requires its own context since it needs to decipher full TLV-s again, and count scopes
            rv += tsch_read_handle_skip( ctxt, &value );
            break;
        }

        return rv;
    }
}

tsch_size_t tsch_read_compound(tsch_compound_reader_context_t *ctxt, tsch_buf_t *message, tsch_read_handler_t handler)
{
    tsch_handler_rv_t rv = 0;
    tsch_buf_t iter;

    if (ctxt->state == TSCH_READ_STATE_DONE)
    {
        rv |= TSCH_READ_HANDLER_RV_DONE;
    }
    if (ctxt->state == TSCH_READ_STATE_FAULT)
    {
        rv |= TSCH_READ_HANDLER_RV_FAULT;
    }

    while (rv < message->len)
    {
        if (ctxt->state == TSCH_READ_STATE_INIT)
        {
            ctxt->state = TSCH_READ_STATE_TAG;
            ctxt->index = 0;
            ctxt->tag.bf = 0;
            ctxt->len = 0;
        }
        else if (ctxt->state == TSCH_READ_STATE_TAG)
        {
            rv += tsch_read_handle_vluint(&ctxt->tag, sizeof(ctxt->tag), &ctxt->index,
                    tsch_buf_slice(&iter, message, rv, 0));
            if (TSCH_READ_IS_DONE(rv))
            {
                TSCH_READ_HANDLER_RV_ERASE(rv);
                if (ctxt->tag.bf == 0)
                {
                    // EOC received
                    ctxt->state = TSCH_READ_STATE_DONE;
                    rv |= TSCH_READ_HANDLER_RV_DONE;
                }
                else if ((ctxt->tag.lc == 1) || (ctxt->tag.lc == 2))
                {
                    ctxt->state = TSCH_READ_STATE_LENGTH;
                    ctxt->index = 0;
                }
                else
                {
                    ctxt->state = TSCH_READ_STATE_HANDLE_BEGIN;
                    ctxt->index = 0;
                }
            }
        }
        else if (ctxt->state == TSCH_READ_STATE_LENGTH)
        {
            rv += tsch_read_handle_vluint(&ctxt->len, sizeof(ctxt->len), &ctxt->index,
                    tsch_buf_slice(&iter, message, rv, 0));
            if (TSCH_READ_IS_DONE(rv))
            {
                TSCH_READ_HANDLER_RV_ERASE(rv);
                ctxt->state = TSCH_READ_STATE_HANDLE_BEGIN;
            }
        }
        else if ( (ctxt->state == TSCH_READ_STATE_HANDLE_BEGIN) || (ctxt->state == TSCH_READ_STATE_HANDLING) )
        {
            // FIXME: in case of lc = 1 the slice is from length field. lc = 0 there is no slice
            rv += handler( tsch_buf_slice(&iter, message, rv, 0) );
            if (TSCH_READ_IS_DONE(rv))
            {
                TSCH_READ_HANDLER_RV_ERASE(rv);
                ctxt->state = TSCH_READ_STATE_INIT;
            }
            else
            {
                ctxt->state = TSCH_READ_STATE_HANDLING;
            }
        }
        else
        {
            // a bug has been found
            rv |= TSCH_READ_HANDLER_RV_FAULT;
        }
    }

    if (TSCH_READ_IS_FAULT(rv))
    {
        ctxt->state = TSCH_READ_STATE_FAULT;
    }
    else if (TSCH_READ_IS_REPEAT(rv))
    {
        // TODO: repeat handling, this makes when handling requires other threads to do something before it can continue
    }
    else
    {
        // TODO: continue reading input stream
    }

    return rv;
}


bool test_simple_tlv(void)
{
    bool rv = true;

    return rv;
}

/**
 * ,===============================================.
 * |  0  |  1  |  2  |  3  |  4  |  5  |  6  |  7  | bit number
 * |-----------------------------------------------|
 * | Slave address 1..255, 0 bcst                  | transfer control protocol
 * | Data area length 0..63 (32)       | tx no     |
 * |-----------------------------------------------|
 * | Data [1] .. [32]                              | stream data bytes
 * | ...                                           |
 * | Data [32]                                     |
 * |-----------------------------------------------|
 * | CRC16 [0]                                     | Error correction
 * | CRC16 [1]                                     | sum calculated starting from address
 * `==============================================='
 * timeout of 1ms for response to start
 *
 * rx & tx no
 * ----------
 * 0 - stream (re)start
 * 1,2,3,1,2,3 - cycling stream counter of handled rx and current tx
 *
 * master   slave
 * rx tx    rx tx
 * 0  0     0  1    normal stream flow
 * 1  1     1  2
 * 2  2     2  3
 * 3  3     3  1
 * 1  1     1  2
 * ...
 * 0  0     0  1    master requests stream reset, on error or on (re)start
 * 1  1     1  2
 * ...
 * x  x     0  0    slave requests stream reset, on error or on (re)start
 * 0  0     0  1    master responds with stream reset
 * 1  1     1  2
 * ...
 * 2  2     2  3
 * 3  3             slave rx line error, CRC mismatch, response timeout
 * 3  3     3  1    master repeats last frame
 * ...
 * 2  2     2  3
 * 3  3     3  1    master rx line error, response rejected CRC mismatch
 * 3  3     3  1    master repeats last frame, slave repeats its last frame
 * 1  1     1  2
 * ...
 * 2  2     2  3
 * 3  3     2  3    slave receive buffer full, slave forms new frame before response
 * 3  3     3  1    master repeats last frame
 * 1  1     1  2
 * ...
 * 2  2     2  3
 * 3  3     3  1    master gets to know that slave received the frame, discards
 *                  master receive buffer full, no transmissions
 * 1  1     1  2
 *
 * a == x; b == x+1 ; c == x-1
 * x1-1 = x3; x1+1 = x2; x2+1 = x3; x3+1 = x1; x0+1 = x1; x0-1 = illegal
 * aaab - normal transceiver
 * aa00 - slave requests stream restart
 * aaca - slave receive buffer full, repeat request
 * ccca - master did not receive slave's frame, slave repeates last frame
 *
 * ab - normal transceiver
 * a0 - slave requests stream restart
 * 0b - master requests stream restart
 * aa - slave receive buffer full, repeat request, but transmits new data
 * ca - master did not receive slave's frame, slave repeates last frame
 *
 * slave: has last tx, and receives
 * tx+0: normal flow: expects master to respond with slave tx, slave increases tx
 * tx+0: slave receive buffer full: repeats its last tx number but with new content
 * tx-1: master did not receive slaves frame: master tx number is slave's tx-1, slave repeats tx and old frame
 * tx-1: master had no response, and slave receive buffer full: repeats its last tx and old frame, slave already has data
 * 0   : stream restart: receives 0, or responds with 0 on restart request
 * tx+1: illegal situation: master sends tx+1 frame => shall request stream restart
 *
 * master: has last tx, and receives
 * tx+1: normal flow, slave sent new frame, master increases its tx number and new frame
 * tx+0: slave receive buffer full, but stream has new data, master keeps tx number and repeats frame
 *     : master did not receive frame, keeps tx number and repeats frame
 * 0   : slave stream restart received, master resets data transfer processes
 * tx-1: illegal situation: master handles it as stream restart request
 *
 */

