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
        blob->buf[0] = 0x07;   // EOF marker END with tag > 0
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
    *iter = tm;
    return iter;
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
    iter->scope = 0;
    iter->lc = 0;
    return iter;
}

/**
 * Return true if the character is EOF (End of File)
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator
 * @return true if it is byte of EOF
 */
bool tsch_iter_is_eof( tsch_iter_t *iter )
{
    return ( (iter->lc == 3) && (iter->tag > 0) && (iter->tag != TSCH_NOTHING));
}

/**
 * Return true if the characer is EOS (End of Scope) or EOF (End of File)
 *
 * @arg iter : tsch_iter_t* - pointer to the iterator
 * @return true if it is byte of EOS or EOF
 */
bool tsch_iter_is_end( tsch_iter_t *iter )
{
    return (iter->lc == 3);
}

/**
 * Format the end of the buffer
 *
 * @param iter : tsch_iter_t - the iterator
 * @return tsch_iter_t
 */
tsch_iter_t* tsch_iter_format( tsch_iter_t *iter )
{
    iter->blob.buf[iter->next] = 7;
    return iter;
}

/**
 * Return true if iterator is ok false if it is broken
 *
 * @arg iter : tsch_iter_t* - the iterator to verify
 */
bool tsch_iter_is_ok( tsch_iter_t *iter )
{
    bool notok = false;
    notok |= iter->blob.len == 0;   // there is no buffer pointed
    notok |= iter->idx == TSCH_NOTHING;   // idx is pointing to nothing
    notok |= iter->idx >= iter->blob.len;   // index is out of buffer or end of buffer
    notok |= iter->next == TSCH_NOTHING;   // next is pointing to nothing
    notok |= iter->next > iter->blob.len;   // next is pointing out of buffer
    notok |= (iter->next == iter->idx) && (iter->val != iter->next);   // iter->val has incorrect value
    notok |= iter->blob.buf == NULL;   // there is no buffer pointed
    return !notok;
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
    if( !tsch_iter_is_ok( iter ) ) return false;
    return (iter->next == iter->idx) && (iter->val == iter->next);
}

/**
 * Return if the iterator is at start of scope
 *
 * @param iter : tsch_iter_t*
 * @return bool
 */
bool tsch_iter_is_scope( tsch_iter_t *iter )
{
    return ( (iter->lc & 3) == 1);
}

/**
 * Return amount of free space in buffer
 *
 * @param iter : tsch_iter_t*
 * @return size_t
 */
tsch_size_t tsch_iter_buff_free( tsch_iter_t *iter )
{
    if( iter->blob.len == 0 ) return 0;
    tsch_iter_t ti = *iter;
    while( (!tsch_iter_is_eof( &ti )) && tsch_iter_is_ok( &ti ) )
    {
        (void)tsch_iter_exit_scope( &ti );
    }
    if( tsch_iter_is_ok( &ti ) )
    {
        return ti.blob.len - ti.idx - 1;
    }
    return 0;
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
    if( iter->next != iter->val ) return TSCH_NOTHING;
    do
    {
        if( !tsch_iter_is_ok( iter ) ) return TSCH_NOTHING;
        if( iter->next >= iter->blob.len )
        {
            iter->blob.len = 0;
            return TSCH_NOTHING;
        }
        x = iter->blob.buf[iter->next];
        if( (s + 1) < (sizeof(tsch_size_t) * 8) )
        {
            // we do not support bigger numbers for vluint
            rv |= ((tsch_size_t)x & 0x7f) << s;
            // FIXME: check also tag overflow, some bits may flow over.
            s += 7;
        }
        else
        {
            rv = TSCH_NOTHING;
        }
        iter->next += 1;
    }
    while( (x & 0x80) == 0x80 );
    iter->val = iter->next;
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
    if( tsch_iter_is_complete( iter ) ) return false;   // the iterator is complete already
    do
    {
        if( !tsch_iter_is_ok( iter ) ) return false;
        b = (x & (~0x7f)) ? 0x80 : 0x00;
        b |= x & 0x7f;
        iter->blob.buf[iter->next++] = b;
        x >>= 7;
    }
    while( x );
    iter->val = iter->next;
    return true;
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
 * Decodes from binary buffer next TLV item and stores info inside iter element.
 * It stays onto the current scope and jumps over the subscope. Also it stays
 * at the end-of-scope or end-of-message item.
 *
 * When returning false, then there was end of scope or end of file or the
 * next element does not exist or the iterator becomes invalid.
 *
 * @return true on success, false on failure.
 */
bool tsch_iter_next( tsch_iter_t *iter )
{
    tsch_size_t tag = 0;
    tsch_size_t len = 0;
    uint16_t sco = iter->scope;
    bool rv = true;

    do
    {
        //
        // This loop is used to recurse over all subscopes,
        // while $sco < $this->p_scope
        //
        if( !tsch_iter_is_ok( iter ) )
        {
            // iterator became invalid
            rv = false;
            continue;   // the while cycle handles the exit
        }
        if( tsch_iter_is_end( iter ) )
        {
            if( sco == iter->scope )
            {
                // we do not step over end
                // this also handles situation where ->p_scope == 0.
                rv = false;
                continue;   // the while cycle handles the exit
            }
            else if( tsch_iter_is_eof( iter ) )
            {
                rv = false;
                continue;   // the while cycle handles the exit
            }
            else
            {
                // we exit from any subscopes
                iter->scope -= 1;
            }
        }
        if( tsch_iter_is_scope( iter ) )
        {
            // we skip over the scope
            iter->scope += 1;
        }
        // advance the iterator
        iter->idx = iter->next;
        iter->val = iter->next;

        // decode tag
        tag = tsch_iter_decode_vluint( iter );
        if( !tsch_iter_is_ok( iter ) )
        {
            return false;   // the iterator became invalid
        }
        iter->lc = tag & 3;
        iter->tag = tag >> 2;

        if( tsch_iter_is_end( iter ) )
        {
            // end of scope
            // we stay at the END marker
            // when tag part of the END is not 0, then it is also end of file
            iter->tag = iter->tag != 0 ? 1 : 0;
            iter->vlen = 0;
            iter->val = TSCH_NOTHING;
            rv = sco < iter->scope;
            continue;   // the while cycle handles the exit
        }

        // decode length
        len = 0;
        if( iter->lc == 2 )
        {
            len = tsch_iter_decode_vluint( iter );
            if( !tsch_iter_is_ok( iter ) )
            {
                return false;   // the iterator became invalid
            }
        }
        iter->vlen = len;

        // verify length, end of buffer e.t.c
        if( len > 0 )
        {
            if( ( (iter->next + len) <= iter->next) ||
                ( (iter->next + len) > iter->blob.len) )
            {
                // the buffer overflow is happening
                iter->val = TSCH_NOTHING;
                iter->blob.len = 0;
                return false;   // the iterator became invalid
            }
            iter->val = iter->next;
            iter->next += len;
        }
        else
        {
            // there value is NULL
            iter->val = TSCH_NOTHING;
        }
    }
    while( rv && (sco < iter->scope) );

    return rv;
}

/**
 * Enter the iterator into subscope if the iterator is at the beginning of scope.
 * Iterator stays to position and becomes clean.
 *
 * @param iter : tsch_iter_t* - the iterator
 * @return bool - true if succeeded false if failed
 */
bool tsch_iter_enter_scope( tsch_iter_t *iter )
{
    bool rv = tsch_iter_is_ok( iter );
    rv = rv && tsch_iter_is_scope( iter );
    if( rv )
    {
        iter->idx = iter->next;
        iter->val = iter->next;
        iter->lc = 0;
        iter->scope += 1;
    }
    return rv;
}

/**
 * Exit the iterator from current scope.
 * It does advance iterator to the next element but keeps it clean.
 *
 *
 * @param iter : tsch_iter_t* - the iterator
 * @return bool - true on success, flase on serious failure
 */
bool tsch_iter_exit_scope( tsch_iter_t *iter )
{
    bool rv = tsch_iter_is_ok( iter );
    while( rv && (!tsch_iter_is_end( iter )) )
    {
        rv = tsch_iter_next( iter );
    }
    if( !tsch_iter_is_ok( iter ) )
    {
        rv = false;
    }
    else if( tsch_iter_is_eof( iter ) )
    {
        // stay at eof
        rv = true;
    }
    else if( iter->scope == 0 )
    {
        // eos at scope 0 is disabled
        rv = false;
        iter->blob.len = 0;   // the iterator is very broken
    }
    else if( tsch_iter_is_end( iter ) )
    {
        iter->idx = iter->next;
        iter->val = iter->next;
        iter->lc = 0;
        iter->scope -= 1;
        rv = true;
    }
    else
    {
        rv = false;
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
    while( tsch_iter_next( iter ) )
    {
        if( iter->tag == tag )
        {
            return true;
        }
    }
    return false;
}

/**
 * Calculate the amount of memory needed for TLV of primitive in message. In case of error
 * it does return 0.
 *
 * When vlen is 0 then tag only length is returned.
 *
 * @param tag : size_t - the tag id
 * @param vlen : size_t - the length needed for value
 * @return size_t - number of bytes needed
 */
tsch_size_t tsch_tlv_size( tsch_size_t tag, tsch_size_t vlen )
{
    tsch_size_t rv = vlen;
    rv += tsch_vluint_len( tag << 2 );
    rv += vlen > 0 ? tsch_vluint_len( vlen ) : 0;
    return rv;
}

/**
 * Append a TLV item at the end of the message.
 *
 * When value is NULL and length is zero, a tag-only item is written. When value is
 * NULL and length is nonzero, the value bytes are filled with zeroes.
 *
 * @param iter : tsch_iter_t* - the prepared iterator
 * @param buf : uint8_t* - pointer to the value buffer
 * @param len : size_t - amount of data in the value field
 * @return size_t - encoded item size, or 0 on error
 */
static tsch_size_t tsch_iter_append( tsch_iter_t *iter, tsch_size_t tag, uint8_t *buf, tsch_size_t len )
{
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( !tsch_iter_is_eof( iter ) ) return 0;

    tsch_iter_t tm = *iter;
    uint8_t end = iter->blob.buf[iter->idx];
    tsch_size_t tlvlen = tsch_tlv_size( tag, len );

    if( ( (iter->idx + tlvlen + 1) > iter->blob.len) ||
        ( (iter->idx + tlvlen + 1) < iter->idx) )
    {
        return 0;
    }
    iter->next = iter->idx + tlvlen;
    tsch_iter_format( iter );

    iter->next = iter->idx;
    iter->val = iter->idx;

    tag <<= 2;
    if( len > 0 ) tag += 2;

    bool ok = tsch_iter_encode_vluint( iter, tag );
    if( len > 0 )
    {
        ok = ok && tsch_iter_encode_vluint( iter, len );
        if( ok )
        {
            if( buf == NULL ) memset( &iter->blob.buf[iter->next], 0x00, len );
            else memcpy( &iter->blob.buf[iter->next], buf, len );
            iter->next += len;
        }
    }
    if( !ok )
    {
        iter->blob.buf[tm.idx] = end;
        *iter = tm;
        return 0;
    }

    tsch_iter_t written = tm;
    written.next = written.idx;
    written.val = written.idx;
    written.lc = 0;
    written.vlen = 0;
    if( !tsch_iter_next( &written ) )
    {
        tm.blob.buf[tm.idx] = end;
        *iter = tm;
        return 0;
    }

    *iter = written;
    return tlvlen;
}

/**
 * Open new scope on the binary stream. Scopes are COLLECTION or VARIADIC
 *
 * @arg iter - the iterator where to append the scope
 * @arg tag - the tag of the scope
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_scope( tsch_iter_t *iter, tsch_size_t tag )
{
    if( !tsch_iter_is_ok( iter ) ) return false;
    if( tsch_iter_is_complete( iter ) && (!tsch_iter_is_eof(iter)) ) return false;   // scope can only be appended
    if( iter->scope == ~(typeof(iter->scope))0 ) return false;   // no more scopes can be added

    // first write it as boolean true
    bool rv = tsch_iter_write_bool( iter, tag, NULL );
    if( (!rv) || (! tsch_iter_is_ok(iter)) ) return false;
    // then add to it the collection flag
    iter->blob.buf[iter->idx] &= ~3;
    iter->blob.buf[iter->idx] += 1;
    iter->lc = 1;
    iter->val = TSCH_NOTHING;
    //iter->scope += 1;
    return true;
}

/**
 * Close lastly open scope
 *
 * @arg iter - the iterator where to append the scope
 *
 * @return false on failure
 * @return true on success
 */
bool tsch_iter_write_end( tsch_iter_t *iter )
{
    if( !tsch_iter_is_ok( iter ) ) return false;
    if( tsch_iter_is_complete( iter ) && (!tsch_iter_is_eof(iter)) ) return false;   // end of scope can only be appended
    if( iter->scope == 0 ) return false;   // nothing to close

    // first write it as single byte tag 0
    tsch_size_t rv = tsch_iter_append( iter, 0, NULL, 0 );
    if( (rv == 0) || (! tsch_iter_is_ok(iter)) ) return false;
    // then turn it to eos
    iter->blob.buf[iter->idx] = 3;
    iter->val = TSCH_NOTHING;
    iter->lc = 3;
    //iter->scope -= 1;
    iter->tag = TSCH_NOTHING;
    return true;
}

/**
 * Read the iterator value field as BOOL
 *
 * @return true if the read was successful
 * @return false if the read was unsuccessful
 */
bool tsch_iter_read_bool( tsch_iter_t *iter, bool *value )
{
    if( !tsch_iter_is_ok( iter ) ) return false;
    if( !tsch_iter_is_complete( iter ) ) return false;
    if( value == NULL ) return false;
    if( iter->vlen == 0 )
    {
        *value = true;
        return true;
    }
    else for( int i = 0; i < iter->vlen; i++ )
    {
        if( iter->blob.buf[iter->val+i] != 0 )
        {
            *value = true;
            return true;
        }
    }
    *value = false;
    return true;
}

/**
 * Write the iterator value field as BOOL.
 * When the value is NULL then the value is considered true and it is stored
 * in the field in shortest possible way (tag only). Otherwise as uint8_t
 * or the entire existing field is filled with value.
 *
 * @arg iter - the iterator
 * @arg value - pointer to value field, if NULL then it is considered true
 *
 * @return true if the write was successful
 * @return false if the write was unsuccessful
 */
bool tsch_iter_write_bool( tsch_iter_t *iter, tsch_size_t tag, bool *value )
{
    return tsch_iter_write_typX( iter, tag, (uint8_t*)value, value ? sizeof(bool) : 0 ) > 0;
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
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( value == NULL ) return 0;
    if( iter->vlen != len ) return 0;
    memcpy( (void*)value, (void*)&iter->blob.buf[iter->val], len );
    return len;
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
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( value == NULL ) return 0;
    if( iter->vlen > value->len ) return 0;

    memcpy( (void*)value->buf, (void*)&iter->blob.buf[iter->val], iter->vlen );
    memset( value->buf + iter->vlen, 0, value->len - iter->vlen );
    return iter->vlen;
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
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( !tsch_iter_is_complete( iter ) ) return 0; // only complete iterator fits

    if( !tsch_iter_is_eof( iter ) ) return 0;
    if( tsch_iter_append( iter, tag, value, len ) == 0 ) return 0;
    return iter->vlen == 0 ? 1 : iter->vlen;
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
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( !tsch_iter_is_complete( iter ) ) return 0;   // only complete iterator fits
    if( value == NULL ) return 0;   // the value must be given
    if( value->len == 0 ) return 0;   // the length shall be more than 0

    if( !tsch_iter_is_eof( iter ) ) return 0;
    return tsch_iter_append( iter, tag, value->buf, value->len ) > 0 ? iter->vlen : 0;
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
    if( value == NULL ) return 0;

    tsch_blob_t tmp = { .buf = (uint8_t*)value };
    tmp.len = strlen( value );

    return tsch_iter_write_blob( iter, tag, &tmp );
}

/**
 * Get the length of the TLV value field
 */
tsch_size_t tsch_iter_vlen( tsch_iter_t *iter )
{
    if( !tsch_iter_is_ok( iter ) ) return 0;
    if( iter->val == TSCH_NOTHING ) return 0;
    if( tsch_iter_is_complete( iter ) )
    {
        return iter->vlen;
    }
    return 0;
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
