/*
 * TauSchema Codec C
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

#include "tschema_codec.h"
#include <stdarg.h>
#include <string.h>

/**
 * Runtime formatting of the buffer.
 * When at the root leve, end of scope is found, it means
 * no more items placed into buffer.
 *
 * @arg blob : tsch_blob_t* - buffer to format
 */
void tsch_format_buf( tsch_blob_t *blob )
{
    if( (blob != NULL) && (blob->buf != NULL) && (blob->len > 0) )
    {
        blob->buf[0] = 0x00;   // TE
    }
}

/**
 * Run-time initiation of the iterator
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator to initialize
 * @arg blob : tsch_blob_t - buffer storage and capacity
 * @return tsch_iter_t* - pointer to the iter
 */
tsch_iter_t* tsch_iter_init( tsch_iter_t *iter, tsch_blob_t blob )
{
    tsch_iter_t tm = TSCH_ITER_INIT( blob );
    tsch_iter_t *rv = NULL;
    if( iter != NULL )
    {
        *iter = tm;
        rv = iter;
    }
    return rv;
}

/**
 * Reset the iterator to the beginning, keep ref to buffer.
 *
 * @param iter : tsch_iter_t* - the iterator to be reset
 * @return tsch_iter_t*
 */
tsch_iter_t* tsch_iter_reset( tsch_iter_t *iter )
{
    iter->idx = 0;
    iter->next = 0;
    iter->val = 0;
    iter->tag = TSCH_NOTHING;
    iter->vlen = 0;
    iter->lc = 0;
    return iter;
}

/**
 * Return true when the iterator points at a decoded TE.
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator
 * @return true if the current item is TE
 */
bool tsch_iter_is_end( tsch_iter_t *iter )
{
    return (iter->tag == 0) && (iter->lc == 0) && (iter->val == TSCH_NOTHING);
}

/**
 * Return true when every iterator in a NULL-terminated argument list points at TE.
 */
bool tsch_iter_is_end_multiple( tsch_iter_t *iter, ... )
{
    bool rv = (iter != NULL);
    va_list args;
    if( rv )
    {
        va_start( args, iter );
        while( (rv) && (iter != NULL) )
        {
            rv = tsch_iter_is_end( iter );
            iter = va_arg( args, tsch_iter_t* );
        }
        va_end( args );
    }
    return rv;
}

/**
 * Format the end of the buffer
 *
 * @param iter : tsch_iter_t - the iterator
 * @return tsch_iter_t
 */
tsch_iter_t* tsch_iter_format( tsch_iter_t *iter )
{
    if( (iter != NULL) && (iter->blob.buf != NULL) && (iter->next < iter->blob.len) )
    {
        iter->blob.buf[iter->next] = 0;
    }
    return iter;
}

/* Malformed input is never repaired in place. Applications may override this
 * weak default to implement their own error handling policy. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
void tsch_iter_invalidate( tsch_iter_t *iter )
{
    iter->blob.len = 0;
}

/**
 * Return true if iterator is ok false if it is broken
 *
 * @arg iter : tsch_iter_t* - the iterator to verify
 */
bool tsch_iter_is_ok( const tsch_iter_t *iter )
{
    bool rv = (iter != NULL);
    if( rv ) { rv = (iter->blob.len > 0); }
    if( rv ) { rv = (iter->idx != TSCH_NOTHING); }
    if( rv ) { rv = (iter->idx < iter->blob.len); }
    if( rv ) { rv = (iter->next != TSCH_NOTHING); }
    if( rv ) { rv = (iter->next <= iter->blob.len); }
    if( rv ) { rv = !((iter->next == iter->idx) && (iter->val != iter->next)); }
    if( rv ) { rv = (iter->blob.buf != NULL); }
    return rv;
}

/**
 * Check if the iterator is complete
 *
 * @return true if all the elements of TLV have been parsed
 */
bool tsch_iter_is_complete( tsch_iter_t *iter )
{
    // we do not check if iter is ok here, because that would reduce dimensions
    return iter->val != iter->next;
}

/**
 * @return true if the value is null
 */
bool tsch_iter_is_null( tsch_iter_t *iter )
{
    return iter->val == TSCH_NOTHING;
}

/**
 * Check if the iterator has not parsed TLV
 *
 * @return true if the iterator is clean for write
 */
bool tsch_iter_is_clean( tsch_iter_t *iter )
{
    bool rv = tsch_iter_is_ok( iter );
    if( rv ) { rv = (iter->next == iter->idx) && (iter->val == iter->next); }
    return rv;
}

/**
 * Return if the iterator is at start of scope
 *
 * @param iter : tsch_iter_t*
 * @return bool
 */
bool tsch_iter_is_scope( tsch_iter_t *iter )
{
    return iter->lc == 3 && iter->tag != TSCH_NOTHING;
}

/**
 * Return amount of free space in buffer
 *
 * @param iter : tsch_iter_t*
 * @return size_t
 */
tsch_size_t tsch_iter_buff_free( tsch_iter_t *iter )
{
    tsch_size_t rv = 0;
    if( (iter != NULL) && (iter->blob.len > 0) )
    {
        tsch_iter_t ti = TSCH_ITER_INIT( iter->blob );
        while( tsch_iter_next( &ti ) ) { }
        if( tsch_iter_is_ok( &ti ) && tsch_iter_is_end( &ti ) ) { rv = ti.blob.len - ti.idx - 1; }
    }
    return rv;
}

/**
 * Decode from binary buffer the variable length unsigned integer
 *
 * @arg iter - the iterator from where to read
 *
 * @return the decoded tag value, or TSCH_NOTHING (all bits set) on failure
 *
 */
tsch_size_t tsch_iter_decode_vluint( tsch_iter_t *iter )
{
    tsch_size_t rv = 0;
    uint8_t x = 0;
    uint8_t s = 0;
    bool ok = (iter != NULL) && (iter->next == iter->val);
    while( ok )
    {
        ok = tsch_iter_is_ok( iter );
        if( ok && (iter->next >= iter->blob.len) )
        {
            tsch_iter_invalidate( iter );
            ok = false;
        }
        if( ok )
        {
            x = iter->blob.buf[iter->next];
            tsch_size_t payload = (tsch_size_t)x & 0x7f;
            if( (s < (sizeof(tsch_size_t) * 8)) && (payload <= (TSCH_NOTHING >> s)) )
            {
                rv |= payload << s;
                s += 7;
            }
            else { rv = TSCH_NOTHING; }
            iter->next += 1;
            ok = ((x & 0x80) == 0x80);
        }
    }
    if( (iter != NULL) && (rv != TSCH_NOTHING) ) { iter->val = iter->next; }
    if( (iter != NULL) && (rv == TSCH_NOTHING) ) { tsch_iter_invalidate( iter ); }
    return rv;
}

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
{
    tsch_size_t x = val;
    uint8_t b = 0;
    bool ok = !tsch_iter_is_complete( iter );
    bool done = false;
    while( ok && !done )
    {
        ok = tsch_iter_is_ok( iter ) && (iter->next < iter->blob.len);
        if( ok )
        {
            b = (x & ~(tsch_size_t)0x7f) ? 0x80 : 0x00;
            b |= x & 0x7f;
            iter->blob.buf[iter->next++] = b;
            x >>= 7;
            done = (x == 0);
        }
    }
    if( tsch_iter_is_ok( iter ) ) { iter->val = iter->next; }
    return (ok) && (done);
}

/**
 * Calculate memory length of the resulting vluint
 *
 * @arg val - the value to encode
 *
 * @return number of bytes it would take
 */
tsch_size_t tsch_vluint_len( tsch_size_t val )
{
    tsch_size_t rv = 0;   // now: rv is number of msbits zeroed
    do
    {
        rv ++;
        val >>= 7;
    }
    while( val > 0 );
    return rv;
}

/**
 * Decode the next item in this iterator's scope. Nested TC items are skipped
 * with a temporary local nesting depth; the iterator stores no scope depth.
 *
 * @return true on success, false on failure.
 */
bool tsch_iter_next( tsch_iter_t *iter )
{
    bool ok = tsch_iter_is_ok( iter ) && !tsch_iter_is_end( iter );
    tsch_size_t pos = ok ? iter->next : 0;
    if( ok && (iter->lc == 3) && (iter->tag != TSCH_NOTHING) )
    {
        tsch_size_t depth = 1;
        while( (ok) && (depth > 0) )
        {
            tsch_iter_t scan = *iter;
            scan.idx = pos;
            scan.next = pos;
            scan.val = pos;
            scan.tag = TSCH_NOTHING;
            scan.lc = 0;
            scan.vlen = 0;

            tsch_size_t txlc = tsch_iter_decode_vluint( &scan );
            if( txlc == TSCH_NOTHING )
            {
                tsch_iter_invalidate( iter );
                ok = false;
            }
            if( ok && (txlc == 0) )
            {
                depth--;
                pos = scan.next;
                continue;
            }

            if( ok )
            {
                uint8_t lc = txlc & 3;
                if( lc == 3 ) { depth++; }
                else if( lc == 1 )
                {
                    uint8_t byte = 0;
                    do
                    {
                        if( scan.next >= scan.blob.len )
                        {
                            tsch_iter_invalidate( iter );
                            ok = false;
                        }
                        if( ok ) { byte = scan.blob.buf[scan.next++]; }
                    }
                    while( (ok) && ((byte & 0x80) != 0) );
                }
                else if( lc == 2 )
                {
                    tsch_size_t len = tsch_iter_decode_vluint( &scan );
                    if( (len == TSCH_NOTHING) || (len > scan.blob.len - scan.next) )
                    {
                        tsch_iter_invalidate( iter );
                        ok = false;
                    }
                    if( ok ) { scan.next += len; }
                }
                pos = scan.next;
            }
        }
    }

    if( ok && (pos >= iter->blob.len) )
    {
        iter->idx = iter->next = pos;
        iter->tag = TSCH_NOTHING;
        iter->val = pos;
        iter->vlen = 0;
        iter->lc = 0;
        ok = false;
    }

    if( ok )
    {
        iter->idx = pos;
        iter->next = pos;
        iter->val = pos;
        tsch_size_t txlc = tsch_iter_decode_vluint( iter );
        ok = (txlc != TSCH_NOTHING);
        if( ok )
        {
            iter->lc = txlc & 3;
            iter->tag = txlc >> 2;
            iter->vlen = 0;
            if( txlc == 0 )
            {
                iter->val = TSCH_NOTHING;
                ok = false;
            }
            else if( iter->lc == 1 )
            {
                tsch_size_t value = iter->next;
                uint8_t byte = 0;
                do
                {
                    if( iter->next >= iter->blob.len )
                    {
                        tsch_iter_invalidate( iter );
                        ok = false;
                    }
                    if( ok ) { byte = iter->blob.buf[iter->next++]; }
                }
                while( (ok) && ((byte & 0x80) != 0) );
                if( ok )
                {
                    iter->val = value;
                    iter->vlen = iter->next - value;
                }
            }
            else if( iter->lc == 2 )
            {
                tsch_size_t len = tsch_iter_decode_vluint( iter );
                if( (len == TSCH_NOTHING) || (len > iter->blob.len - iter->next) )
                {
                    tsch_iter_invalidate( iter );
                    ok = false;
                }
                if( ok )
                {
                    iter->vlen = len;
                    iter->val = iter->next;
                    iter->next += len;
                }
            }
            else { iter->val = TSCH_NOTHING; }
        }
    }
    return ok;
}

/**
 * Fill separate iterator storage for the contents of a TC item.
 *
 * @param iter : tsch_iter_t* - the iterator
 * @return bool - true if succeeded false if failed
 */
bool tsch_iter_enter_scope( tsch_iter_t *scope, const tsch_iter_t *parent )
{
    bool rv = (scope != NULL) && (parent != NULL);
    if( rv ) { rv = tsch_iter_is_ok( parent ); }
    if( rv ) { rv = (parent->lc == 3) && (parent->next < parent->blob.len); }
    if( rv )
    {
        tsch_blob_t contents = {
            .buf = parent->blob.buf + parent->next,
            .len = parent->blob.len - parent->next
        };
        *scope = (tsch_iter_t)TSCH_ITER_INIT( contents );
    }
    return rv;
}

/**
 * Advance the iterator to the next tag in the scope.
 *
 * @arg tag - the tag that is looked for
 *
 * @return true if the iteration was successful
 * @return false if the iteration failed
 */
bool tsch_iter_go_to_tag( tsch_iter_t *iter, tsch_size_t tag )
{
    bool rv = false;
    while( tsch_iter_next( iter ) )
    {
        if( iter->tag == tag )
        {
            rv = true;
            break;
        }
    }
    return rv;
}

/**
 * Calculate the amount of memory needed for TLV of primitive in message. In case of error
 * it does return 0.
 *
 * @param tag : size_t - the tag id
 * @param vlen : size_t - the length needed for value
 * @return size_t - number of bytes needed
 */
tsch_size_t tsch_tlv_size( tsch_size_t tag, tsch_size_t vlen )
{
    tsch_size_t rv = 0;
    if( tag <= (TSCH_NOTHING >> 2) )
    {
        rv = vlen;
        rv += tsch_vluint_len( (tag << 2) | 2 );
        rv += tsch_vluint_len( vlen );
    }
    return rv;
}

/**
 * Append one simple-TLV item immediately before the current TE.
 *
 * @param iter : tsch_iter_t* - the prepared iterator
 * @param buf : uint8_t* - pointer to the value buffer
 * @param len : size_t - amount of data in the value field
 * @return size_t - encoded item size, or 0 on error
 */
static tsch_size_t tsch_iter_append( tsch_iter_t *iter, tsch_size_t tag, uint8_t lc,
    const uint8_t *buf, tsch_size_t len )
{
    tsch_size_t rv = 0;
    bool ok = (iter != NULL);
    bool changed = false;
    tsch_iter_t original = {0};
    tsch_iter_t position = {0};
    if( ok )
    {
        original = *iter;
        position = original;
    }
    if( ok ) { ok = tsch_iter_is_ok( &position ); }
    if( ok && tsch_iter_is_clean( &position ) )
    {
        ok = !(tsch_iter_next( &position ) || !tsch_iter_is_end( &position ));
    }
    if( ok )
    {
        ok = tsch_iter_is_end( &position ) && !((tag == 0) && (lc == 0)) &&
            (lc <= 3) && (tag <= (TSCH_NOTHING >> 2));
    }
    tsch_size_t txlc = (tag << 2) | lc;
    if( ok ) { ok = (txlc != TSCH_NOTHING); }
    tsch_size_t tag_len = tsch_vluint_len( txlc );
    tsch_size_t header_len = tag_len;
    if( ok && (lc == 2) ) { header_len += tsch_vluint_len( len ); }
    tsch_size_t available = ok ? position.blob.len - position.idx : 0;
    if( ok ) { ok = (header_len < available) && (len < available - header_len); }
    tsch_size_t encoded_len = header_len + len;
    if( ok )
    {
        *iter = position;
        changed = true;
        iter->next = iter->idx;
        iter->val = iter->idx;
        ok = tsch_iter_encode_vluint( iter, txlc );
        if( ok && (lc == 2) ) { ok = tsch_iter_encode_vluint( iter, len ); }
    }
    if( ok && (len > 0) )
    {
        if( buf == NULL ) { memset( iter->blob.buf + iter->next, 0, len ); }
        else { memcpy( iter->blob.buf + iter->next, buf, len ); }
        iter->next += len;
    }
    if( ok )
    {
        iter->blob.buf[iter->next] = 0;
        iter->tag = tag;
        iter->lc = lc;
        iter->vlen = ((lc == 1) || (lc == 2)) ? len : 0;
        iter->val = (lc == 1) ? iter->idx + tag_len :
            ((lc == 2) ? iter->idx + header_len : TSCH_NOTHING);
        if( (lc != 3) && (tsch_iter_next( iter ) || !tsch_iter_is_end( iter )) ) { ok = false; }
    }
    if( !ok && changed )
    {
        original.blob.buf[original.idx] = 0;
        *iter = original;
    }
    if( ok ) { rv = encoded_len + ((lc == 3) ? 1 : 0); }
    return rv;
}

/**
 * Open new scope on the binary stream. Scopes are COLLECTION or VARIADIC
 *
 * @arg iter - the iterator positioned at the TE where the collection is appended
 * @arg tag - the tag of the scope
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_scope( tsch_iter_t *iter, tsch_size_t tag )
{
    return tsch_iter_append( iter, tag, 3, NULL, 0 ) > 0;
}

/**
 * Close a scope at TE and supply the automatic TE for its parent.
 *
 * @arg iter - the independently managed scope iterator
 * @arg parent - iterator on the enclosing TC, or NULL
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_end( tsch_iter_t *iter, tsch_iter_t *parent )
{
    bool ok = tsch_iter_is_ok( iter );
    tsch_iter_t advanced_parent = {0};
    if( ok ) { ok = tsch_iter_is_end( iter ) && (iter->next < iter->blob.len); }
    if( ok && (parent != NULL) )
    {
        ok = (parent != iter) && tsch_iter_is_ok( parent ) && (parent->lc == 3) &&
            (parent->blob.buf + parent->next == iter->blob.buf) &&
            (parent->blob.len - parent->next == iter->blob.len);
    }
    if( ok && (parent != NULL) )
    {
        advanced_parent = *parent;
        advanced_parent.idx = parent->next + iter->next;
        advanced_parent.next = advanced_parent.idx + 1;
        advanced_parent.val = TSCH_NOTHING;
        advanced_parent.tag = 0;
        advanced_parent.vlen = 0;
        advanced_parent.lc = 0;
        ok = tsch_iter_is_ok( &advanced_parent ) && tsch_iter_is_end( &advanced_parent );
    }
    if( ok )
    {
        iter->blob.buf[iter->next] = 0;
        if( parent != NULL ) { *parent = advanced_parent; }
        *iter = (tsch_iter_t){ 0 };
    }
    return ok;
}

/**
 * Read the iterator value field as BOOL
 *
 * @return true if the read was successful
 * @return false if the read was unsuccessful
 */
bool tsch_iter_read_bool( tsch_iter_t *iter, bool *value )
{
    uint64_t decoded = 0;
    bool rv = (value != NULL);
    if( rv ) { rv = tsch_iter_read_uint( iter, (uint8_t *)&decoded, sizeof(decoded) ) != 0; }
    if( rv ) { rv = (decoded <= 1); }
    if( rv ) { *value = (decoded != 0); }
    return rv;
}

/**
 * Append a BOOL in TV form.
 *
 * @arg iter - the iterator
 * @arg value - pointer to value field, if NULL then it is considered true
 *
 * @return true if the write was successful
 * @return false if the write was unsuccessful
 */
bool tsch_iter_write_bool( tsch_iter_t *iter, tsch_size_t tag, bool *value )
{
    bool rv = (value != NULL);
    if( rv ) { rv = tsch_iter_write_uint( iter, tag, *value ? 1 : 0 ) > 0; }
    return rv;
}

bool tsch_iter_write_flag( tsch_iter_t *iter, tsch_size_t tag )
{
    return tsch_iter_append( iter, tag, 0, NULL, 0 ) > 0;
}

static tsch_size_t encode_uint64( uint8_t *buf, uint64_t value )
{
    tsch_size_t len = 0;
    do
    {
        uint8_t byte = value & 0x7f;
        value >>= 7;
        if( value != 0 ) byte |= 0x80;
        buf[len++] = byte;
    }
    while( value != 0 );
    return len;
}

tsch_size_t tsch_iter_write_uint( tsch_iter_t *iter, tsch_size_t tag, uint64_t value )
{
    uint8_t encoded[10];
    tsch_size_t len = encode_uint64( encoded, value );
    return tsch_iter_append( iter, tag, 1, encoded, len ) > 0 ? len : 0;
}

tsch_size_t tsch_iter_read_uint( tsch_iter_t *iter, uint8_t *value, tsch_size_t size )
{
    bool ok = tsch_iter_is_ok( iter ) && (iter->lc == 1) && (value != NULL) && (size > 0) && (size <= 8);
    uint64_t decoded = 0;
    uint8_t shift = 0;
    for( tsch_size_t i = 0; (ok) && (i < iter->vlen); i++ )
    {
        uint8_t byte = iter->blob.buf[iter->val + i];
        if( (shift >= 64) || ((shift == 63) && ((byte & 0x7e) != 0)) ) { ok = false; }
        if( ok )
        {
            decoded |= (uint64_t)(byte & 0x7f) << shift;
            shift += 7;
        }
    }
    if( ok && (size < 8) ) { ok = (decoded < ((uint64_t)1 << (size * 8))); }
    if( ok ) { memcpy( value, &decoded, size ); }
    return ok ? size : 0;
}

tsch_size_t tsch_iter_write_sint( tsch_iter_t *iter, tsch_size_t tag, int64_t value )
{
    uint8_t encoded[10];
    tsch_size_t len = 0;
    bool more;
    do
    {
        uint8_t byte = value & 0x7f;
        value >>= 7;
        more = !((value == 0 && (byte & 0x40) == 0) || (value == -1 && (byte & 0x40) != 0));
        if( more ) byte |= 0x80;
        encoded[len++] = byte;
    }
    while( more );
    return tsch_iter_append( iter, tag, 1, encoded, len ) > 0 ? len : 0;
}

tsch_size_t tsch_iter_read_sint( tsch_iter_t *iter, uint8_t *value, tsch_size_t size )
{
    bool ok = tsch_iter_is_ok( iter ) && (iter->lc == 1) && (value != NULL) && (size > 0) && (size <= 8);
    uint64_t encoded = 0;
    uint8_t shift = 0;
    uint8_t byte = 0;
    for( tsch_size_t i = 0; (ok) && (i < iter->vlen); i++ )
    {
        byte = iter->blob.buf[iter->val + i];
        uint8_t payload = byte & 0x7f;
        if( shift > 63 ) { ok = false; }
        if( ok && (shift == 63) )
        {
            ok = (payload == 0) || (payload == 0x7f);
            if( ok ) { encoded |= (uint64_t)(payload & 1) << 63; }
        }
        else if( ok )
        {
            encoded |= (uint64_t)payload << shift;
        }
        shift += 7;
    }
    if( ok && (shift < 64) && ((byte & 0x40) != 0) ) { encoded |= UINT64_MAX << shift; }
    int64_t decoded;
    memcpy( &decoded, &encoded, sizeof(decoded) );
    if( ok && (size < 8) )
    {
        int64_t min = -((int64_t)1 << (size * 8 - 1));
        int64_t max = ((int64_t)1 << (size * 8 - 1)) - 1;
        ok = (decoded >= min) && (decoded <= max);
    }
    if( ok ) { memcpy( value, &decoded, size ); }
    return ok ? size : 0;
}

/**
 * Read the iterator value field as any finite value
 *
 * @arg iter - the iterator
 * @arg value - pointer to the value to copy the value over
 * @arg len - length of the finite value memory field
 *
 * @return 0 on failure
 * @return number of bytes read out
 */
tsch_size_t tsch_iter_read_typX( tsch_iter_t *iter, uint8_t *value, tsch_size_t len )
{
    bool ok = tsch_iter_is_ok( iter );
    if( ok ) { ok = (iter->lc == 2) && (value != NULL) && (iter->vlen == len); }
    if( ok ) { memcpy( (void*)value, (void*)&iter->blob.buf[iter->val], len ); }
    return ok ? len : 0;
}

/**
 * Read the iterator value field as any blob, the blob must have more memory than
 * the iterator value field. If less than blob len is read, the remainder of blob is
 * filled with 0 bytes.
 *
 *
 * @arg iter - the iterator
 * @arg value - pointer to the blob where to copy the value over
 *
 * @return 0 on failure
 * @return number of bytes read out
 */
tsch_size_t tsch_iter_read_blob( tsch_iter_t *iter, tsch_blob_t *value )
{
    bool ok = tsch_iter_is_ok( iter );
    if( ok ) { ok = (iter->lc == 2) && (value != NULL) && (iter->vlen <= value->len); }
    if( ok )
    {
        memcpy( (void*)value->buf, (void*)&iter->blob.buf[iter->val], iter->vlen );
        memset( value->buf + iter->vlen, 0, value->len - iter->vlen );
    }
    return ok ? iter->vlen : 0;
}


/**
 * Append any finite value at the end of the message.
 * When value is NULL, and length is 0 a null item will be written.
 * When value is NULL and length is >0 the appended value is filled with 0x00.
 * The buffer and iterator remain unchanged when the complete item does not fit.
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - pointer to the value to copy the value from
 * @arg len - length of the finite value memory field
 *
 * @return 0 on failure
 * @return number of value bytes written, for null return 1
 */
tsch_size_t tsch_iter_write_typX( tsch_iter_t *iter, tsch_size_t tag, uint8_t *value, tsch_size_t len )
{
    tsch_size_t rv = tsch_iter_append( iter, tag, 2, value, len );
    if( rv > 0 ) { rv = (iter->vlen == 0) ? 1 : iter->vlen; }
    return rv;
}

/**
 * Write the blob into the value field.
 * The complete blob is appended.
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - the pointer to blob
 *
 * @return 0 on failure
 * @return size written from blob data on success
 */
tsch_size_t tsch_iter_write_blob( tsch_iter_t *iter, tsch_size_t tag, tsch_blob_t *value )
{
    bool ok = tsch_iter_is_ok( iter );
    if( ok ) { ok = (value != NULL); }
    tsch_size_t rv = 0;
    if( ok && (tsch_iter_append( iter, tag, 2, value->buf, value->len ) > 0) ) { rv = value->len; }
    return rv;
}

/**
 * Write the string into the value field. String is handled as blob with 0 ending buffer.
 *
 *
 * @arg iter - the iterator
 * @arg tag - the tag value
 * @arg value - the pointer to string
 *
 * @return 0 on failure
 * @return size written on success
 */
tsch_size_t tsch_iter_write_utf8( tsch_iter_t *iter, tsch_size_t tag, char *value )
{
    tsch_blob_t tmp = {0};
    if( value != NULL )
    {
        tmp.buf = (uint8_t*)value;
        tmp.len = strlen( value );
    }
    return (value != NULL) ? tsch_iter_write_blob( iter, tag, &tmp ) : 0;
}

/**
 * Get the length of the TLV value field
 */
tsch_size_t tsch_iter_vlen( tsch_iter_t *iter )
{
    tsch_size_t rv = 0;
    bool ok = tsch_iter_is_ok( iter );
    if( ok ) { ok = (iter->val != TSCH_NOTHING) && tsch_iter_is_complete( iter ); }
    if( ok ) { rv = iter->vlen; }
    return rv;
}

/**
 * Produce result blob that references only slice of orig blob.
 *
 * @param result : tsch_blob_t* - the memory field of produced blob reference
 * @param orig : tsch_blob_t* - the memory fileld of original blob reference
 * @param offset : size_t - the offset in the original blob
 * @param len : size_t - the amount of bytes in resulting blob reference
 * @return
 */
tsch_blob_t* tsch_blob_slice( tsch_blob_t *result, tsch_blob_t *orig, tsch_size_t offset, tsch_size_t len )
{
    *result = *orig;
    if( ( (offset + len) > offset) && (offset <= result->len) )
    {
        // no memory access fault would happen
        result->buf += offset;
        result->len -= offset;
        result->len = result->len > len ? len : result->len;
    }
    else
    {
        result->len = 0;
    }
    return result;
}
