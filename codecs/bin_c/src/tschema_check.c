/*
 * TauSchema Check C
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

#include "tschema_check.h"
#include "string.h"
#include <stdarg.h>

bool tsch_schema_init( tsch_schema_t *schema, tsch_blob_t tlv )
{
    tsch_iter_t iter;

    (void)tsch_iter_init( &iter, tlv );
    schema->rows.buf = NULL;
    schema->rows.len = 0;
    schema->names.buf = NULL;
    schema->names.len = 0;
    schema->descriptions.buf = NULL;
    schema->descriptions.len = 0;

    while( tsch_iter_next( &iter ) )
    {
        switch( iter.tag )
        {
            case 1:
            {
                // names
                schema->names.buf = &iter.blob.buf[iter.val];
                schema->names.len = tsch_iter_vlen( &iter );
                break;
            }
            case 2:
            {
                // descriptions
                schema->descriptions.buf = &iter.blob.buf[iter.val];
                schema->descriptions.len = tsch_iter_vlen( &iter );
                break;
            }
            case 3:
            {
                // rows
                schema->rows.buf = &iter.blob.buf[iter.val];
                schema->rows.len = tsch_iter_vlen( &iter );
                break;
            }
            default:
            // skip the item that we do not know about
                break;
        }
    }
    return tsch_iter_is_ok( &iter );
}

tsch_size_t tsch_schema_name_n( tsch_schema_t *schema, char *name_x )
{
    if( schema == NULL || name_x == NULL || schema->names.buf == NULL || schema->names.len == 0 ) return 0;

    tsch_size_t low = 0;
    tsch_size_t high = schema->names.len;

    while( low < high )
    {
        tsch_size_t start = low + (high - low) / 2;
        while( start > low && schema->names.buf[start - 1] != 0 ) start--;

        tsch_size_t end = start;
        while( end < high && schema->names.buf[end] != 0 ) end++;
        if( end == high ) return 0;   // malformed table: string is not terminated

        int order = strcmp( name_x, (char*)&schema->names.buf[start] );
        if( order == 0 ) return start;
        if( order < 0 ) high = start;
        else low = end + 1;
    }

    return 0;
}

tsch_size_t tsch_schema_str( const tsch_blob_t *strings, char *name_x, tsch_size_t name_len, tsch_size_t name_n )
{
    if( name_x == NULL || name_len == 0 ) return 0;

    name_x[0] = 0;
    if( strings == NULL || strings->buf == NULL ) return 0;
    if( name_n >= strings->len ) return 0;

    const uint8_t *source = &strings->buf[name_n];
    tsch_size_t available = strings->len - name_n;
    const uint8_t *terminator = memchr( source, 0, available );
    if( terminator == NULL ) return 0;

    tsch_size_t source_len = terminator - source;
    tsch_size_t copy_len = source_len < name_len - 1 ? source_len : name_len - 1;
    memcpy( name_x, source, copy_len );
    name_x[copy_len] = 0;
    return source_len;
}

bool tsch_flatrow_init( tsch_flatrow_t *row, tsch_schema_t *schema )
{
    row->schema = schema;
    row->item = 0;
    row->name = 0;
    row->desc = 0;
    row->ntype = TSCH_NONE;
    row->sub = 0;
    row->next = 0;
    return true;
}

bool tsch_flatrow_decode( tsch_flatrow_t *row, tsch_size_t idx )
{
    tsch_iter_t iter;

    if( idx >= row->schema->rows.len ) return false;

    tsch_blob_t rows = {
        .buf = row->schema->rows.buf + idx,
        .len = row->schema->rows.len - idx
    };
    tsch_iter_init( &iter, rows );

    row->item = tsch_iter_decode_vluint( &iter );
    if( row->item == TSCH_NOTHING ) return false;

    row->name = tsch_iter_decode_vluint( &iter );
    if( row->item == TSCH_NOTHING ) return false;

    tsch_size_t encoded_type = tsch_iter_decode_vluint( &iter );
    if( encoded_type == TSCH_NOTHING ) return false;
    static const tsch_ntype_t schema_types[] = {
        TSCH_NONE, TSCH_FLAG, TSCH_BOOL, TSCH_UINT, TSCH_SINT,
        TSCH_FLOAT, TSCH_UTF8, TSCH_BLOB, TSCH_COLLECTION, TSCH_VARIADIC
    };
    if( encoded_type >= sizeof(schema_types) / sizeof(schema_types[0]) ) return false;
    row->ntype = schema_types[encoded_type];

    row->sub = tsch_iter_decode_vluint( &iter );
    if( row->sub == TSCH_NOTHING ) return false;

    row->next = tsch_iter_decode_vluint( &iter );
    if( row->next == TSCH_NOTHING ) return false;

    if( (row->schema->descriptions.buf != NULL) && (row->schema->descriptions.len > 0) )
    {
        row->desc = tsch_iter_decode_vluint( &iter );
        if( row->desc == TSCH_NOTHING ) return false;
    }

    return true;
}

bool tsch_flater_init( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg )
{
    if( (flat == NULL) || (schema == NULL) || (msg.buf == NULL) || (msg.len == 0) ) return false;
    (void)tsch_iter_init( &flat->iter, msg );
    (void)tsch_flatrow_init( &flat->row, schema );
    flat->scope = 0;
    flat->idx = TSCH_NOTHING;
    return true;
}

tsch_flater_t* tsch_flater_reset( tsch_flater_t *flat )
{
    flat->idx = TSCH_NOTHING;
    tsch_flatrow_decode(&flat->row, flat->scope);
    tsch_iter_reset( &flat->iter );
    return flat;
}

bool tsch_flater_enter_scope( tsch_flater_t *scope, const tsch_flater_t *parent )
{
    if( scope == NULL || parent == NULL || scope == parent || parent->idx == 0 ||
        parent->idx == TSCH_NOTHING || parent->row.sub == 0 ||
        (parent->row.ntype != TSCH_COLLECTION && parent->row.ntype != TSCH_VARIADIC) ) return false;

    tsch_flater_t child = *parent;
    child.scope = parent->idx;
    child.idx = TSCH_NOTHING;
    if( child.iter.blob.buf != NULL && !tsch_iter_enter_scope( &child.iter, &parent->iter ) ) return false;
    *scope = child;
    return true;
}

#if 0
static tsch_size_t tsch_nargs( va_list argptr )
{
    tsch_size_t rv = 0;
    while( va_arg(argptr, tsch_size_t) > 0 ) rv ++;
    return rv;
}
#endif

static tsch_flater_t* v_tausch_flater_go_to( tsch_flater_t *flat, const tsch_flater_t *initial, va_list argptr )
{
    if( flat == NULL || initial == NULL || flat == initial ) return NULL;
    *flat = *initial;

    tsch_size_t item;
    while( (item = va_arg( argptr, tsch_size_t )) > 0 )
    {
        if( (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (flat->row.sub > 0) )
        {
            tsch_flater_t child;
            if( !tsch_flater_enter_scope( &child, flat ) )
            {
                flat->idx = 0;
                break;
            }
            *flat = child;
        }
        //start from the beginning of scope
        tsch_flatrow_decode( &flat->row, flat->scope );
        flat->idx = flat->row.sub;
        tsch_flatrow_decode( &flat->row, flat->idx );

        while( (flat->idx > 0) && (flat->idx != TSCH_NOTHING) )
        {
            if( flat->row.name == item )
            {
                // the item was found from schema, find it from the binary too
                if( (flat->iter.blob.buf == NULL) || (tsch_iter_go_to_tag( &flat->iter, flat->row.item )) )
                {
                    break;
                }
                flat->idx = 0;
            }
            else
            {
                flat->idx = flat->row.next;
            }
            tsch_flatrow_decode( &flat->row, flat->idx );
        }
    }

    va_end( argptr );

    return flat;
}

tsch_flater_t* tsch_flater_go_to_donotuse( tsch_flater_t *flat, const tsch_flater_t *initial, ... )
{
    va_list argptr;

    if( flat == NULL || initial == NULL || flat == initial ) return NULL;
    if( initial->idx == 0 )
    {
        *flat = *initial;
        return flat;
    }

    va_start( argptr, initial );

    return v_tausch_flater_go_to( flat, initial, argptr );
}

static bool tsch_flater_go_to_end( tsch_flater_t *flater )
{
    tsch_iter_t it = flater->iter;
    while( tsch_iter_next( &it ) )
    {
    }
    if( !tsch_iter_is_ok( &it ) || !tsch_iter_is_end( &it ) ) return false;

    flater->iter = it;
    flater->idx = TSCH_NOTHING;
    tsch_flatrow_decode( &flater->row, flater->scope );
    return true;
}

#if !TSCH_FLATER_PERMISSIVE
static bool tsch_iter_tag_is_first_in_scope( tsch_iter_t *item )
{
    tsch_iter_t scan = TSCH_ITER_INIT( item->blob );

    while( tsch_iter_next( &scan ) )
    {
        if( scan.idx == item->idx ) return true;
        if( scan.idx > item->idx || scan.tag == item->tag ) return false;
    }
    return false;
}

static bool tsch_iter_collection_is_unique( tsch_iter_t *scope )
{
    tsch_iter_t item = TSCH_ITER_INIT( scope->blob );

    while( tsch_iter_next( &item ) )
    {
        if( !tsch_iter_tag_is_first_in_scope( &item ) ) return false;
    }
    return tsch_iter_is_ok( &item ) && tsch_iter_is_end( &item );
}

static bool tsch_flater_collection_item_is_valid( tsch_flater_t *flat )
{
    if( flat->scope != 0 )
    {
        tsch_flatrow_t scope;
        if( !tsch_flatrow_init( &scope, flat->row.schema ) ||
            !tsch_flatrow_decode( &scope, flat->scope ) ) return false;
        if( scope.ntype == TSCH_VARIADIC ) return true;
        if( scope.ntype != TSCH_COLLECTION ) return false;
    }
    return tsch_iter_tag_is_first_in_scope( &flat->iter );
}
#endif

tsch_flater_t* tsch_flater_next( tsch_flater_t *flat )
{
    if( flat->iter.blob.buf == NULL )
    {
        // we do not have binary iterator, only flat tree iteration
        if( flat->idx == TSCH_NOTHING )
        {
            // we have initiated iterator
            tsch_flatrow_decode( &flat->row, flat->scope );
            flat->idx = flat->row.sub;
            tsch_flatrow_decode( &flat->row, flat->idx );
        }
        else if( flat->idx > 0 )
        {
            flat->idx = flat->row.next;
            tsch_flatrow_decode( &flat->row, flat->idx );
        }
    }
    // now if we iterate with binary message too, the approach is different
    else
    {
        do
        {
            if( !tsch_iter_next( &flat->iter ) )
            {
                flat->idx = 0;
                tsch_flatrow_decode( &flat->row, flat->idx );
                break;
            }

            // start search from the beginning of the scope of schema
            tsch_flatrow_decode( &flat->row, flat->scope );
            flat->idx = flat->row.sub;
            tsch_flatrow_decode( &flat->row, flat->idx );

            while( (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (flat->iter.tag != flat->row.item) )
            {
                flat->idx = flat->row.next;
                tsch_flatrow_decode( &flat->row, flat->idx );
            }
#if !TSCH_FLATER_PERMISSIVE
            if( flat->idx != 0 && flat->idx != TSCH_NOTHING &&
                !tsch_flater_collection_item_is_valid( flat ) )
            {
                flat->idx = 0;
                tsch_flatrow_decode( &flat->row, flat->idx );
            }
#endif
        }
        while( TSCH_FLATER_PERMISSIVE && flat->idx == 0 );
    }
    return flat;
}

tsch_flater_t* tsch_flater_go_eof( tsch_flater_t *flat )
{
    tsch_flater_reset( flat );
    if( flat->iter.blob.buf != NULL )
    {
        while( tsch_iter_next( &flat->iter ) ) { }
        if( !tsch_iter_is_end( &flat->iter ) )
        {
            tsch_flater_reset( flat );
        }
    }
    return flat;
}

char* tsch_flater_tag_x( tsch_flater_t *flat )
{
    uint8_t *buf = flat->row.schema->names.buf;
    if( (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (buf != NULL) )
    {
        return (char*)buf + flat->row.name;
    }
    return 0;
}

static bool valconv_uint2uint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    uint64_t in = 0;
    memcpy( &in, from, fromlen );
    memcpy( to, &in, tolen );
    for( int i = tolen; i < fromlen; i++ )
    {
        if( from[i] != 0 ) return false;
    }
    return true;
}

static bool valconv_uint2sint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    uint64_t in = 0;
    memcpy( &in, from, fromlen );
    memcpy( to, &in, tolen );
    if( to[tolen - 1] >= 128 ) return false;
    for( int i = tolen; i < fromlen; i++ )
    {
        if( from[i] != 0 ) return false;
    }
    return true;
}

static bool valconv_sint2uint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    uint64_t in = 0;
    if( from[fromlen - 1] >= 128 ) return false;
    memcpy( &in, from, fromlen );
    memcpy( to, &in, tolen );
    for( int i = tolen; i < fromlen; i++ )
    {
        if( from[i] != 0 ) return false;
    }
    return true;
}

static bool valconv_sint2sint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    int64_t in = 0;
    if( from[fromlen - 1] >= 128 ) in = -1;
    memcpy( &in, from, fromlen );
    memcpy( to, &in, tolen );
    for( int i = tolen; i < fromlen; i++ )
    {
        if( (from[i] != 0) && (from[i] != 255) ) return false;
    }
    return true;
}

static bool valconv_float2float( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    double resd;
    uint64_t in;
    memcpy( &in, from, fromlen );
    if( fromlen == 4 )
    {
        resd = *(float*)&in;
    }
    else if( fromlen == 8 )
    {
        resd = *(double*)&in;
    }
    else
    {
        return false;
    }
    if( tolen == 4 )
    {
        float resf = (float)resd;
        memcpy( to, &resf, tolen );
    }
    else if( tolen == 8 )
    {
        memcpy( to, &resd, tolen );
    }
    else
    {
        return false;
    }
    return true;
}

static bool valconv_float2uint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    uint64_t res = 0;
    uint64_t in;
    memcpy( &in, from, fromlen );
    if( fromlen == 4 )
    {
        res = *(float*)&in;
    }
    else if( fromlen == 8 )
    {
        res = *(double*)&in;
    }
    else
    {
        return false;
    }
    memcpy( to, &res, tolen );
    for( int i = tolen; i < fromlen; i++ )
    {
        if( ((uint8_t*)&res)[i] != 0 ) return false;
    }
    return true;
}

static bool valconv_float2sint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    int64_t res = 0;
    uint64_t in;
    memcpy( &in, from, fromlen );
    if( fromlen == 4 )
    {
        res = *(float*)&in;
    }
    else if( fromlen == 8 )
    {
        res = *(double*)&in;
    }
    else
    {
        return false;
    }
    memcpy( to, &res, tolen );
    for( int i = tolen; i < fromlen; i++ )
    {
        if( ( ((uint8_t*)&res)[i] != 0) && ( ((uint8_t*)&res)[i] != 255) ) return false;
    }
    return true;
}

static bool valconv_uint2float( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    uint64_t res = 0;
    memcpy( (void*)&res, (void*)from, fromlen );
    if( tolen == 4 )
    {
        *(float*)to = res;
    }
    else if( tolen == 8 )
    {
        *(double*)to = res;
    }
    else
    {
        return false;
    }
    return true;
}

static bool valconv_sint2float( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    int64_t res = 0;
    if( from[fromlen - 1] >= 128 ) res = -1;
    memcpy( (void*)&res, (void*)from, fromlen );
    if( tolen == 4 )
    {
        *(float*)to = res;
    }
    else if( tolen == 8 )
    {
        *(double*)to = res;
    }
    else
    {
        return false;
    }
    return true;
}

static bool valconv_bool2bool( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    *to = *from;
    return true;
}

static bool valconv_bool2uint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    *to = *from;
    return true;
}

static bool valconv_bool2sint( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    *to = *from;
    return true;
}

static bool valconv_bool2float( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    if( tolen == 4 )
    {
        *(float*)to = *from != 0 ? 1.0 : 0.0;
    }
    else if( tolen == 8 )
    {
        *(double*)to = *from != 0 ? 1.0 : 0.0;
    }
    else
    {
        return false;
    }
    return true;
}

static bool valconv_uint2bool( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    for( int i = 0; i < fromlen; i++ )
    {
        if( from[i] != 0 )
        {
            *to = 1;
            break;
        }
    }
    return true;
}

static bool valconv_sint2bool( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    return valconv_uint2bool( to, tolen, from, fromlen );
}

static bool valconv_float2bool( uint8_t *to, uint8_t tolen, uint8_t *from, uint8_t fromlen )
{
    memset( to, 0, tolen );
    if( fromlen == 4 )
    {
        float f = *(float*)from;
        *to = ( (f > 0.001) || (f < -0.001)) ? 1 : 0;
    }
    else if( fromlen == 8 )
    {
        double f = *(double*)from;
        *to = ( (f > 0.001) || (f < -0.001)) ? 1 : 0;
    }
    else if( fromlen == 16 )
    {
        long double f = *(long double*)from;
        *to = ( (f > 0.001) || (f < -0.001)) ? 1 : 0;
    }
    else
    {
        return false;
    }
    return true;
}

static bool ntype_is_numeric( tsch_ntype_t typ )
{
    return typ == TSCH_BOOL || typ == TSCH_UINT || typ == TSCH_SINT || typ == TSCH_FLOAT;
}

static bool valconv( tsch_ntype_t totyp, uint8_t *to, uint8_t tolen, tsch_ntype_t fromtyp, uint8_t *from,
    uint8_t fromlen )
{
    if( (fromlen > 8) || (tolen > 8) ) return false;
    if( !ntype_is_numeric( fromtyp ) || !ntype_is_numeric( totyp ) ) return false;
    if( (fromtyp == TSCH_BOOL && fromlen != sizeof(bool)) ||
        (totyp == TSCH_BOOL && tolen != sizeof(bool)) ) return false;
    if( totyp == TSCH_FLOAT )
    {
        if( fromtyp == TSCH_FLOAT )
        {
            return valconv_float2float( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_SINT )
        {
            return valconv_sint2float( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_UINT )
        {
            return valconv_uint2float( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_BOOL )
        {
            return valconv_bool2float( to, tolen, from, fromlen );
        }
        else
        {
            return false;
        }
    }
    else if( totyp == TSCH_SINT )
    {
        if( fromtyp == TSCH_FLOAT )
        {
            return valconv_float2sint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_SINT )
        {
            return valconv_sint2sint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_UINT )
        {
            return valconv_uint2sint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_BOOL )
        {
            return valconv_bool2sint( to, tolen, from, fromlen );
        }
        else
        {
            return false;
        }
    }
    else if( totyp == TSCH_UINT )
    {
        if( fromtyp == TSCH_FLOAT )
        {
            return valconv_float2uint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_SINT )
        {
            return valconv_sint2uint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_UINT )
        {
            return valconv_uint2uint( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_BOOL )
        {
            return valconv_bool2uint( to, tolen, from, fromlen );
        }
        else
        {
            return false;
        }
    }
    else if( totyp == TSCH_BOOL )
    {
        if( fromtyp == TSCH_FLOAT )
        {
            return valconv_float2bool( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_SINT )
        {
            return valconv_sint2bool( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_UINT )
        {
            return valconv_uint2bool( to, tolen, from, fromlen );
        }
        else if( fromtyp == TSCH_BOOL )
        {
            return valconv_bool2bool( to, tolen, from, fromlen );
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}

static tsch_size_t v_tsch_flater_read_any( tsch_flater_t *flat, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len, va_list argptr )
{
    tsch_size_t rv = 0;
    // go to position if indexes are provided
    tsch_flater_t fl;
    v_tausch_flater_go_to( &fl, flat, argptr );

    if( fl.idx == 0 ) return 0;   // finding the item has failed, nothing to read

    // now we are in position for reading
    if( ( (fl.row.ntype == TSCH_BLOB) || (fl.row.ntype == TSCH_UTF8)) && (typ == TSCH_BLOB) )
    {
        // using BLOB read method
        tsch_blob_t tmp = { .buf = buf, .len = len };
        rv = tsch_iter_read_blob( &fl.iter, &tmp );
    }
    else if( fl.row.ntype == TSCH_UINT )
    {
        uint64_t res = 0;
        if( !tsch_iter_read_uint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) rv = 0;
        else if( valconv( typ, buf, len, TSCH_UINT, (uint8_t*)&res, sizeof(res) ) )
        {
            rv = len;
        }
    }
    else if( fl.row.ntype == TSCH_SINT )
    {
        int64_t res = 0;
        if( !tsch_iter_read_sint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) rv = 0;
        else if( valconv( typ, buf, len, TSCH_SINT, (uint8_t*)&res, sizeof(res) ) )
        {
            rv = len;
        }
    }
    else if( fl.row.ntype == TSCH_FLOAT )
    {
        tsch_size_t vlen = tsch_iter_vlen( &fl.iter );
        uint64_t res = 0;
        if( vlen > sizeof(res) || !tsch_iter_read_typX( &fl.iter, (uint8_t*)&res, vlen ) ) rv = 0;
        else if( valconv( typ, buf, len, TSCH_FLOAT, (uint8_t*)&res, vlen ) )
        {
            rv = len;
        }
    }
    else if( fl.row.ntype == TSCH_BOOL )
    {
        // read out TSCH_BOOL-s, make type conversion if needed
        uint64_t res = 0;
        if( !tsch_iter_read_bool( &fl.iter, (bool*)&res ) ) rv = 0;
        else if( valconv( typ, buf, len, fl.row.ntype, (uint8_t*)&res, sizeof(bool) ) )
        {
            rv = len;
        }
    }
    else if( fl.row.ntype == TSCH_FLAG && fl.iter.lc == 0 )
    {
        bool res = true;
        if( valconv( typ, buf, len, TSCH_BOOL, (uint8_t*)&res, sizeof(res) ) ) rv = len;
    }
    else
    {
        rv = 0;   // we do not know how to read such thing
    }

    return rv;
}

tsch_size_t tsch_flater_read_any( tsch_flater_t *flat, tsch_ntype_t typ, uint8_t *buf, tsch_size_t len, ... )
{
    va_list argptr;

    if( flat->idx == 0 ) return 0;   // the flaterator is stuck

    if( flat->iter.blob.buf == NULL ) return 0;   // no iterator provided

    va_start( argptr, len );

    return v_tsch_flater_read_any( flat, typ, buf, len, argptr );
}

tsch_size_t tsch_flater_read_blob( tsch_flater_t *flat, tsch_blob_t *blob, ... )
{
    va_list argptr;

    if( flat->idx == 0 ) return 0;   // the flaterator is stuck

    if( flat->iter.blob.buf == NULL ) return 0;   // no iterator provided

    va_start( argptr, blob );

    return v_tsch_flater_read_any( flat, TSCH_BLOB, blob->buf, blob->len, argptr );
}

tsch_size_t tsch_flater_write_any( tsch_flater_t *flat, tsch_size_t nam, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len )
{
    if( flat->idx == 0 ) return 0;   // the flaterator is stuck

    if( flat->iter.blob.buf == NULL ) return 0;   // no iterator provided

    tsch_flater_t initial = *flat;
    if( !tsch_flater_go_to_end( &initial ) || !tsch_iter_is_end( &initial.iter ) ) return 0;

    tsch_blob_t message = initial.iter.blob;
    initial.iter.blob.buf = NULL;
    tsch_flater_t fl;
    tsch_flater_go_to( &fl, &initial, nam );
    fl.iter.blob = message;

    if( fl.idx == 0 ) return 0;   // failed to find location for writing

    //analyze the method we need to handle
    if( (typ == TSCH_BLOB) || (typ == TSCH_UTF8) )
    {
        if( (fl.row.ntype == TSCH_BLOB) || (fl.row.ntype == TSCH_UTF8) )
        {
            tsch_blob_t tmp = { .buf = buf, .len = len };
            return tsch_iter_write_blob( &fl.iter, fl.row.item, &tmp );
        }
        else
        {
            return 0;   // illegal write possibility
        }
    }
    else if( ntype_is_numeric( typ ) )
    {
        uint8_t result[8] = { 0 };
        if( fl.row.ntype == TSCH_FLAG )
        {
            bool value = false;
            if( buf == NULL || !valconv( TSCH_BOOL, (uint8_t*)&value, sizeof(value), typ, buf, len ) || !value )
                return 0;
            return tsch_iter_write_flag( &fl.iter, fl.row.item ) ? 1 : 0;
        }
        if( !ntype_is_numeric( fl.row.ntype ) ) return 0;
        tsch_size_t tolen = fl.row.ntype == TSCH_BOOL ? sizeof(bool) :
            fl.row.ntype == TSCH_FLOAT ? len : sizeof(uint64_t);

        if( tolen == 0 )
        {
            // No simple-TLV numeric type has a zero-sized representation.
            if( fl.row.ntype != TSCH_BOOL )
            {
                return 0;   // disablec combination
            }
            else
            {
                // go through conversion
                if( (buf != NULL) && (!valconv( TSCH_BOOL, result, 1, typ, buf, len )) ) return 0;   // no conversion
                else result[0] = (uint8_t)true;
                if( tsch_iter_write_bool( &fl.iter, fl.row.item, buf ? (bool*)result : (bool*)NULL ) ) return 1;
                else return 0;
            }
        }
        else
        {
            if( (len == 0) )
            {
                return 0;   // illegal combination
            }
            else if( buf == NULL )
            {
                // writing cleared field
                if( fl.row.ntype == TSCH_FLOAT )
                    return tsch_iter_write_typX( &fl.iter, fl.row.item, NULL, tolen );
                return 0;
            }
            else
            {
                // go through conversion
                if( !valconv( fl.row.ntype, result, tolen, typ, buf, len ) ) return 0;   // no conversion
                if( fl.row.ntype == TSCH_UINT )
                {
                    uint64_t value = 0;
                    memcpy( &value, result, tolen );
                    return tsch_iter_write_uint( &fl.iter, fl.row.item, value );
                }
                if( fl.row.ntype == TSCH_SINT )
                {
                    int64_t value = result[tolen - 1] & 0x80 ? -1 : 0;
                    memcpy( &value, result, tolen );
                    return tsch_iter_write_sint( &fl.iter, fl.row.item, value );
                }
                if( fl.row.ntype == TSCH_BOOL )
                {
                    bool value = result[0] != 0;
                    return tsch_iter_write_bool( &fl.iter, fl.row.item, &value ) ? 1 : 0;
                }
                return tsch_iter_write_typX( &fl.iter, fl.row.item, result, tolen );
            }
        }
    }

    return 0;
}

tsch_size_t tsch_flater_write_blob( tsch_flater_t *flat, tsch_size_t nam, tsch_blob_t *blob )
{
    return tsch_flater_write_any( flat, nam, TSCH_BLOB, blob->buf, blob->len );
}

tsch_size_t tsch_flater_write_str( tsch_flater_t *flat, tsch_size_t nam, char *str )
{
    return tsch_flater_write_any( flat, nam, TSCH_UTF8, (uint8_t*)str, strnlen( str, flat->iter.blob.len ) );
}

bool tsch_flater_write_scope( tsch_flater_t *flat, tsch_size_t nam, tsch_flater_scope_writer_f writer )
{
    if( (flat == NULL) || (writer == NULL) || (flat->iter.blob.buf == NULL) ) return false;

    tsch_flater_t original = *flat;
    tsch_flater_t fl_ini = *flat;
    if( !tsch_flater_go_to_end( &fl_ini ) || !tsch_iter_is_end( &fl_ini.iter ) ) return false;
    tsch_size_t append_idx = fl_ini.iter.idx;
    tsch_blob_t message = fl_ini.iter.blob;
    tsch_iter_t root_before = TSCH_ITER_INIT( message );
    while( tsch_iter_next( &root_before ) ) { }
    if( !tsch_iter_is_end( &root_before ) ) return false;
    tsch_size_t root_end_before = root_before.idx;

    fl_ini.iter.blob.buf = NULL;
    tsch_flater_t scope_item;
    tsch_flater_go_to( &scope_item, &fl_ini, nam );
    scope_item.iter.blob = message;
    if( (scope_item.idx == 0) || (scope_item.row.sub == 0) ) return false;

    bool rv = tsch_iter_write_scope( &scope_item.iter, scope_item.row.item );
    tsch_flater_t fl;
    rv = rv && tsch_flater_enter_scope( &fl, &scope_item );
    rv = rv && writer( &fl );
    rv = rv && tsch_flater_go_to_end( &fl ) && tsch_iter_is_end( &fl.iter );
    tsch_iter_t parent_end = scope_item.iter;
    rv = rv && tsch_iter_write_end( &fl.iter, &parent_end );

#if !TSCH_FLATER_PERMISSIVE
    if( rv && scope_item.row.ntype == TSCH_COLLECTION )
    {
        tsch_iter_t scope_iter = scope_item.iter;
        tsch_iter_t child;
        rv = tsch_iter_enter_scope( &child, &scope_iter ) &&
            tsch_iter_collection_is_unique( &child );
    }
#endif

    if( !rv )
    {
        tsch_iter_t root_after = TSCH_ITER_INIT( message );
        while( tsch_iter_next( &root_after ) ) { }
        if( tsch_iter_is_end( &root_after ) && root_after.idx >= root_end_before )
        {
            tsch_size_t inserted = root_after.idx - root_end_before;
            memmove( message.buf + append_idx, message.buf + append_idx + inserted,
                root_end_before - append_idx + 1 );
        }
        *flat = original;
        return false;
    }

    *flat = scope_item;
    return true;
}
