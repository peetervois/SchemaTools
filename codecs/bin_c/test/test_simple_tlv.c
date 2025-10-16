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
        TSCH_READ_STATE_INIT = 0,
        TSCH_READ_STATE_FAULT,
        TSCH_READ_STATE_TAG,
        TSCH_READ_STATE_LENGTH,
        TSCH_READ_STATE_HANDLE_BEGIN,
        TSCH_READ_STATE_HANDLING,
        TSCH_READ_STATE_DONE
    } state;

    /**
     * the read out tag
     */
    tsch_taglc_t tag;

    /**
     * the read out length field
     */
    uint64_t len;

    /**
     * context specific field:
     *
     * TSCH_READ_STATE_HANDLE_BEGIN
     * contains number of significant bits stored into length field
     *
     * TSCH_READ_STATE_HANDLING
     * re-purposed for handling the tag value field, like filling string field
     */
    tsch_size_t index;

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
    uint16_t msglen;

    slice_t name;
}
TSCH_CONSTR_DEVICE_INFO__info_t;


tsch_handler_rv_t read_TSCH_CONSTR_DEVICE_INFO__info(TSCH_CONSTR_DEVICE_INFO__info_t *datastruct,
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
            rv |= TSCH_READ_HANDLER_RV_SKIP;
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
        // TODO: repeat handling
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
