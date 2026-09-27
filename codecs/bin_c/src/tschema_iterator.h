/*
 * TauSchema Iterator C
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of author nor the names of
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef SRC_TSCHEMA_ITERATOR_H_
#define SRC_TSCHEMA_ITERATOR_H_

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifndef tsch_size_t
#warning "tsch_size_t is not defined, you need to define it on command line: -Dtsch_size_t=uint16_t "
#define tsch_size_t uint8_t
#endif

#define TSCH_NOTHING (~(tsch_size_t)0)

/**
 * Blob structure that tracks the available memory size and the number of bytes used.
 *
 * The Blob is assumed by tschema methods to be fully filled. If your blob is partially
 * filled and you need to keep track of all available memory, then create another temporary
 * Blob that does have exactly the amount of data in len field.
 *
 * @code
 * TSCH_BLOB_NEW( mymemory, 100 ); // avoid allocating stack with huge blobs !
 *
 * void shortblob_example( void )
 * {
 *   // produce clone of the mymemory blob
 *   tsch_blob_t actual = mymemory;
 *   // now fill in the data, will also fill into mymemory.buf since it is the same
 *   static const uint8_t text[] = "This is something";
 *   memcpy( actual.buf, text, sizeof(text) - 1 );
 *   actual.len = sizeof(text) - 1;
 *   // ready to use the blob
 *   use_the_blob( &actual );
 * }
 * @endcode
 */
typedef struct
{
    /// Pointer to the buffer start
    uint8_t *buf;
    /// length of the buffer in bytes
    tsch_size_t len;
} tsch_blob_t;

/** Accumulating raw-iterator diagnostics. Successful operations do not clear them. */
typedef enum
{
    TSCH_ITER_OK = 0,
    TSCH_ITER_MISSING = 1u << 0,
    TSCH_ITER_CLAMP_MIN = 1u << 1,
    TSCH_ITER_CLAMP_MAX = 1u << 2,
    TSCH_ITER_MALFORMED = 1u << 3
} tsch_iter_status_t;

/**
 * Compile time creation of blob. It does reserve memory in stack or globals.
 *
 * @arg name - the name of the blob variable
 * @arg size - numbr of bytes the blob shall hold
 */
#define TSCH_BLOB_NEW( name, size )\
    uint8_t name ## _buf[ size ];\
    tsch_blob_t name = { .buf = name ## _buf, .len = size }

/**
 * Produce result blob that references only slice of orig blob.
 *
 * @param result : tsch_blob_t* - the memory field of produced blob reference
 * @param orig : const tsch_blob_t* - the memory field of original blob reference
 * @param offset : size_t - the offset in the original blob
 * @param len : size_t - the amount of bytes in resulting blob reference
 * @return result on success, NULL on invalid arguments or an out-of-range slice.
 *         A zero-length slice is valid. On failure, result is cleared when it is not NULL.
 */
tsch_blob_t* tsch_blob_slice( tsch_blob_t *result, const tsch_blob_t *orig, tsch_size_t offset, tsch_size_t len );


typedef struct
{
    /// Current scope storage and remaining capacity, relative to this scope.
    tsch_blob_t blob;

    /// Pointer to start of current iterator.
    tsch_size_t idx;

    /// Pointer to index position of next item.
    tsch_size_t next;

    /// Index of the value field, or TSCH_NOTHING when the form has no value.
    /** If val == next, the iterator has not decoded a complete item yet.
     */
    tsch_size_t val;

    /// Tag value of the item.
    tsch_size_t tag;

    /// Length of the value part.
    tsch_size_t vlen;

    /// The two-bit simple-TLV item form: TF=0, TV=1, TLV=2, TC=3.
    uint8_t lc : 2;

    /// Trust TL lengths while skipping nested items; never enable for unvalidated input.
    uint8_t trust_tl : 1;
    uint8_t unused : 5;

    /// Accumulated tsch_iter_status_t bits; clear explicitly with tsch_iter_reset_status().
    uint8_t status;

} tsch_iter_t;

/**
 * Initialise an iterator that reads an existing message.
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator to initialize
 * @arg blob : tsch_blob_t - message storage and length
 * @return tsch_iter_t* - pointer to the iter
 */
tsch_iter_t* tsch_iter_init_input( tsch_iter_t *iter, tsch_blob_t blob )
;

/**
 * Initialise an iterator that appends a new message.
 *
 * The supplied storage must be writable and non-empty. The initializer writes
 * the root TE at its beginning, so the returned iterator is ready for append.
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator to initialize
 * @arg blob : tsch_blob_t - writable message storage and capacity
 * @return tsch_iter_t* - pointer to iter on success, NULL on invalid output storage
 */
tsch_iter_t* tsch_iter_init_output( tsch_iter_t *iter, tsch_blob_t blob )
;

/**
 * Compile-time initiation of the iterator
 *
 * @arg value : tsch_blob_t - buffer storage and capacity
 */
#define TSCH_ITER_INIT( value ) \
{\
	.blob = (value), \
	.idx = 0, \
	.next = 0, \
	.val = 0, \
	.tag = TSCH_NOTHING, \
	.vlen = 0, \
	.lc = 0, \
	.trust_tl = 0, \
	.status = TSCH_ITER_OK \
}

/**
 * Reset the iterator to the beginning, keep ref to buffer.
 *
 * @param iter : tsch_iter_t* - the iterator to be reset
 * @return tsch_iter_t*
 */
tsch_iter_t* tsch_iter_reset( tsch_iter_t *iter )
;

/** Enable TL-length jumps while advancing past TC contents. Does not skip visible current-scope items. */
tsch_iter_t* tsch_iter_trust_tl( tsch_iter_t *iter );

/** Clear accumulated diagnostics without changing iterator position or decoded state. */
tsch_iter_t* tsch_iter_reset_status( tsch_iter_t *iter );

/**
 * Methods for copying data out from the TLV value field. Use tsch_iter_vlen()
 * explicitly when only the encoded value length is needed.
 *
 * @arg iter - pointer to iterator object
 * @arg value - pointer to variable field where to copy
 *
 * For tsch_blob_t, len is the destination capacity on entry and the decoded
 * value length on success. It remains unchanged on failure.
 *
 * @return true on success
 * @return false on failure
 */
#define tsch_iter_read( iter, value ) _Generic((value), \
    bool*:        tsch_iter_read_bool( (iter), (bool*)(value) ), \
    uint8_t*:     tsch_iter_read_uint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    uint16_t*:    tsch_iter_read_uint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    uint32_t*:    tsch_iter_read_uint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    uint64_t*:    tsch_iter_read_uint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    int8_t*:      tsch_iter_read_sint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    int16_t*:     tsch_iter_read_sint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    int32_t*:     tsch_iter_read_sint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    int64_t*:     tsch_iter_read_sint( (iter), (uint8_t*)(value), sizeof(*(value)) ), \
    char*:        restricted__use_blob_instead(), \
    tsch_blob_t*: tsch_iter_read_blob( (iter), (tsch_blob_t*)(value) ), \
    void*:        restricted__use_blob_instead(), \
    default:      tsch_iter_read_typX( (iter), (uint8_t*)(value), sizeof((value)[0]) ) \
)

/**
 * Methods for copying data from memory to TLV binary
 *
 * @arg iter - pointer to iterator object
 * @arg tag - value of the tag
 * @arg var - pointer to variable field
 *
 * @return true on success
 * @return false on failure
 */
#define tsch_iter_write( iter, tag, value ) _Generic((value), \
    bool*:        tsch_iter_write_bool( (iter), (tsch_size_t)(tag), (bool*)(value) ), \
    uint8_t*:     tsch_iter_write_uint( (iter), (tsch_size_t)(tag), *(uint8_t*)(value) ), \
    uint16_t*:    tsch_iter_write_uint( (iter), (tsch_size_t)(tag), *(uint16_t*)(value) ), \
    uint32_t*:    tsch_iter_write_uint( (iter), (tsch_size_t)(tag), *(uint32_t*)(value) ), \
    uint64_t*:    tsch_iter_write_uint( (iter), (tsch_size_t)(tag), *(uint64_t*)(value) ), \
    int8_t*:      tsch_iter_write_sint( (iter), (tsch_size_t)(tag), *(int8_t*)(value) ), \
    int16_t*:     tsch_iter_write_sint( (iter), (tsch_size_t)(tag), *(int16_t*)(value) ), \
    int32_t*:     tsch_iter_write_sint( (iter), (tsch_size_t)(tag), *(int32_t*)(value) ), \
    int64_t*:     tsch_iter_write_sint( (iter), (tsch_size_t)(tag), *(int64_t*)(value) ), \
    char*:        tsch_iter_write_utf8( (iter), (tsch_size_t)(tag), (char*)(value) ), \
    tsch_blob_t*: tsch_iter_write_blob( (iter), (tsch_size_t)(tag), (tsch_blob_t*)(value) ), \
    void*:        tsch_iter_write_flag( (iter), (tsch_size_t)(tag) ), \
    default:      tsch_iter_write_typX( (iter), (tsch_size_t)(tag), (uint8_t*)(value), sizeof((value)[0]) ) \
)

/**
 * Return true if the iterator points at TE.
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator
 * @return true if the iterator points at a decoded TE item
 */
bool tsch_iter_is_end( tsch_iter_t *iter )
;

/**
 * Return true when every supplied iterator points at a decoded TE.
 * The argument list must be terminated with NULL and must contain at least
 * one iterator.
 *
 * @arg iter - first iterator to check
 * @arg ... - additional tsch_iter_t pointers followed by NULL
 * @return true if every supplied iterator points at TE
 */
bool tsch_iter_is_end_multiple( tsch_iter_t *iter, ... )
;

/**
 * Handle malformed input detected while iterating.
 *
 * The library provides a weak default implementation that invalidates the
 * iterator by setting its blob length to zero. Applications may provide a
 * strong definition to implement their own error handling policy.
 *
 * @arg iter : tsch_iter_t* - iterator that detected malformed input
 */
void tsch_iter_invalidate( tsch_iter_t *iter )
;

/**
 * Return true if iterator is ok false if it is broken
 *
 * @arg iter : tsch_iter_t* - the iterator to verify
 */
bool tsch_iter_is_ok( const tsch_iter_t *iter )
;

/**
 * Check if the iterator is complete
 *
 * @return true if all the elements of TLV have been parsed
 */
bool tsch_iter_is_complete( tsch_iter_t *iter )
;

/**
 * Check if the iterator has not parsed TLV
 *
 * @return true if the iterator is clean for write
 */
bool tsch_iter_is_clean( tsch_iter_t *iter )
;

/**
 * Return amount of free space in buffer
 *
 * @param iter : tsch_iter_t*
 * @return size_t
 */
tsch_size_t tsch_iter_buff_free( tsch_iter_t *iter )
;

/**
 * Decode from binary buffer the variable length unsigned integer
 *
 * @arg iter - the iterator from where to read
 *
 * @return the decoded tag value, or ~0 (all bits set) on failure
 *
 */
tsch_size_t tsch_iter_decode_vluint( tsch_iter_t *iter )
;

/**
 * Encode to binary buffer the variable length unsigned integer
 *
 * @arg iter - the iterator where towrite
 * @arg val - the value to write
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_encode_vluint( tsch_iter_t *iter, tsch_size_t val )
;

/**
 * Calculate memory length of the resulting vluint
 *
 * @arg val - the value to encode
 *
 * @return number of bytes it would take
 */
tsch_size_t tsch_vluint_len( tsch_size_t val )
;

/**
 * Decodes from binary buffer next TLV item and stores info inside iter element.
 * It stays in the current scope and skips complete nested TC items. The local
 * nesting depth used while skipping is not stored in the iterator. If
 * tsch_iter_trust_tl() was called, TL controls inside a skipped TC can jump
 * over their covered bytes after a bounds check. Only use this for trusted
 * or previously validated input.
 *
 * A child iterator stops at its TE. A root iterator also stops at TE when one is
 * present; for a root message without TE, the application supplies the message
 * boundary through blob.len. In either case false is returned at the boundary.
 *
 * @return true on success, false on failure.
 */
bool tsch_iter_next( tsch_iter_t *iter )
;

/** Return true when the current item is the TL block-length control element. */
bool tsch_iter_is_tl( const tsch_iter_t *iter );

/** Read the current TL block length without changing iterator position. */
bool tsch_iter_read_tl( tsch_iter_t *iter, tsch_size_t *length );

/**
 * Validate that the current TL covers complete items in this scope and ends at
 * a same-scope item boundary. Nested TC items must end inside the block.
 * This function leaves the iterator unchanged.
 */
bool tsch_iter_validate_tl( const tsch_iter_t *iter );

/**
 * Trust the current TL and position the iterator so the next tsch_iter_next()
 * starts at its destination. Only arithmetic and buffer bounds are checked;
 * call tsch_iter_validate_tl() first for untrusted input.
 */
bool tsch_iter_skip_tl( tsch_iter_t *iter );

/** Append a canonical TL control element and advance the iterator to TE. */
bool tsch_iter_write_tl( tsch_iter_t *iter, tsch_size_t length );

/**
 * Append a TL whose value occupies exactly width VLUINT bytes, initialized to
 * zero, and return the writable value field in reservation. This intentionally
 * permits the TL-specific non-canonical zero encoding used for later patching.
 */
bool tsch_iter_reserve_tl( tsch_iter_t *iter, tsch_size_t width, tsch_blob_t *reservation );

/** Patch an exact-width TL reservation without resizing it. */
bool tsch_tl_patch( tsch_blob_t reservation, tsch_size_t length );

/**
 * Initialize a new iterator for the contents of the TC item at parent.
 * The first child position must be inside the blob so that it contains either
 * the first child item or the automatically supplied TE.
 * The child blob starts at that position and its indexes start at zero, making
 * reset return to the beginning of this scope rather than the parent message.
 *
 * One byte at the end of the parent's remaining storage is excluded from the
 * child. Each nested scope therefore excludes its enclosing scope's trailing TE
 * without storing a depth counter. This function enters an existing input TC;
 * tsch_iter_write_scope() atomically creates and enters a new output TC.
 *
 * @param scope : tsch_iter_t* - child iterator storage to initialize
 * @param parent : tsch_iter_t* - iterator pointing at TC
 * @return bool - true if succeeded false if failed
 */
bool tsch_iter_enter_scope( tsch_iter_t *scope, const tsch_iter_t *parent )
;

/**
 * Advance the iterator to the next tag in the scope.
 *
 * @arg tag - the tag that is looked for
 *
 * @return true if the iteration was successful
 * @return false if the iteration failed
 */
bool tsch_iter_go_to_tag( tsch_iter_t *iter, tsch_size_t tag )
;

/**
 * Calculate the amount of memory needed for TLV of primitive in message. In case of error
 * it does return 0.
 *
 * @param tag : size_t - the tag id
 * @param vlen : size_t - the length needed for value
 * @return size_t - number of bytes needed
 */
tsch_size_t tsch_tlv_size( tsch_size_t tag, tsch_size_t vlen )
;

/**
 * Open new scope on the binary stream. Scopes are COLLECTION or VARIADIC
 *
 * @arg scope - child iterator storage initialized to the new scope contents
 * @arg parent - a clean output iterator, or one positioned at the TE where the
 *               collection is appended
 * @arg tag - the tag of the scope
 *
 * On success parent remains on the TC item and scope points at the new empty
 * scope's decoded TE, ready for immediate writes. The two iterator objects must
 * be distinct. On failure neither iterator nor the binary message is changed.
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_scope( tsch_iter_t *scope, tsch_iter_t *parent, tsch_size_t tag )
;

/**
 * Close an independently managed scope after it reaches TE by supplying the
 * automatic TE used by its parent iterator. When parent is not NULL, it must
 * still point at the TC from which iter was created; it is advanced to the TE
 * following the closed child. The child excludes the final byte reserved by
 * scope entry. On success iter is invalidated.
 *
 * @arg iter - the independently managed scope iterator
 * @arg parent - iterator on the enclosing TC, or NULL when it is not retained
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_end( tsch_iter_t *iter, tsch_iter_t *parent )
;

/**
 * Read the iterator value field as BOOL
 *
 * @return true if the read was successful
 * @return false if the read was unsuccessful
 */
bool tsch_iter_read_bool( tsch_iter_t *iter, bool *value )
;

/**
 * Append a BOOL as a TV item and advance the iterator to the new automatic TE.
 *
 * @arg iter - the iterator
 * @arg value - pointer to the value; NULL is rejected
 *
 * @return true if the write was successful
 * @return false if the write was unsuccessful
 */
bool tsch_iter_write_bool( tsch_iter_t *iter, tsch_size_t tag, bool *value )
;

/** Append a TF item and advance the iterator to the new automatic TE. */
bool tsch_iter_write_flag( tsch_iter_t *iter, tsch_size_t tag );

/** Append an unsigned TV value and advance to TE, or read an unsigned TV value. */
bool tsch_iter_write_uint( tsch_iter_t *iter, tsch_size_t tag, uint64_t value );
bool tsch_iter_read_uint( tsch_iter_t *iter, uint8_t *value, tsch_size_t size );

/** Append a signed TV value and advance to TE, or read a signed TV value. */
bool tsch_iter_write_sint( tsch_iter_t *iter, tsch_size_t tag, int64_t value );
bool tsch_iter_read_sint( tsch_iter_t *iter, uint8_t *value, tsch_size_t size );

/**
 * Read the iterator value field as any finite value
 *
 * @arg iter - the iterator
 * @arg value - pointer to the value to copy the value over
 * @arg len - length of the finite value memory field
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_read_typX( tsch_iter_t *iter, uint8_t *value, tsch_size_t len )
;

/**
 * Read the iterator value field as any blob. The blob must have at least as much
 * memory as the iterator value field. If less than blob capacity is read, the remainder is
 * filled with 0 bytes.
 *
 *
 * @arg iter - the iterator
 * @arg value - pointer to the blob where to copy the value over
 *
 * On success value->len is changed from buffer capacity to the decoded length.
 * On failure value and its buffer remain unchanged.
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_read_blob( tsch_iter_t *iter, tsch_blob_t *value )
;

/**
 * Append any finite value at the end of the message.
 * When value is NULL, and length is 0 a null item will be written.
 * When value is NULL and length is >0 the appended value is filled with 0x00.
 * The buffer and iterator remain unchanged when the complete item does not fit.
 * On success the iterator advances to the new automatic TE.
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - pointer to the value to copy the value from
 * @arg len - length of the finite value memory field
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_write_typX( tsch_iter_t *iter, tsch_size_t tag, uint8_t *value, tsch_size_t len )
;

/**
 * Append the complete blob at the end of the message.
 * The output and iterator remain unchanged if it does not fit.
 * On success the iterator advances to the new automatic TE.
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - the pointer to blob
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_write_blob( tsch_iter_t *iter, tsch_size_t tag, tsch_blob_t *value )
;

/**
 * Write the string into the value field. String is handled as blob with 0 ending buffer.
 *
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - the pointer to string
 *
 * @return true on success
 * @return false on failure
 */
bool tsch_iter_write_utf8( tsch_iter_t *iter, tsch_size_t tag, char *value )
;

/**
 * Get the length of the TLV value field
 */
tsch_size_t tsch_iter_vlen( tsch_iter_t *iter );

/**
 * Function that shall never be implemented => linking must fail
 */
void restricted__use_blob_instead( void );

#endif /* SRC_TSCHEMA_ITERATOR_H_ */
