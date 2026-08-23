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
#include <float.h>
#include <math.h>
#include <stdarg.h>

bool tsch_schema_init( tsch_schema_t *schema, tsch_blob_t tlv )
{
    tsch_iter_t iter;
    bool rv = true;

    (void)tsch_iter_init_input( &iter, tlv );
    schema->rows.buf = NULL;
    schema->rows.len = 0;
    schema->names.buf = NULL;
    schema->names.len = 0;
    schema->descriptions.buf = NULL;
    schema->descriptions.len = 0;

    while( (rv) && (tsch_iter_next( &iter )) )
    {
        switch( iter.tag )
        {
            case 1:
            {
                // names
                rv = tsch_blob_slice( &schema->names, &iter.blob, iter.val, tsch_iter_vlen( &iter ) ) != NULL;
                break;
            }
            case 2:
            {
                // descriptions
                rv = tsch_blob_slice( &schema->descriptions, &iter.blob, iter.val, tsch_iter_vlen( &iter ) ) != NULL;
                break;
            }
            case 3:
            {
                // rows
                rv = tsch_blob_slice( &schema->rows, &iter.blob, iter.val, tsch_iter_vlen( &iter ) ) != NULL;
                break;
            }
            default:
            // skip the item that we do not know about
                break;
        }
    }
    if( rv ) { rv = tsch_iter_is_ok( &iter ); }
    return rv;
}

tsch_size_t tsch_schema_name_n( tsch_schema_t *schema, char *name_x )
{
    tsch_size_t rv = 0;
    tsch_size_t low = 0;
    tsch_size_t high = 0;
    bool ok = (schema != NULL) && (name_x != NULL) && (schema->names.buf != NULL) && (schema->names.len > 0);
    bool done = false;
    if( ok ) { high = schema->names.len; }

    while( (ok) && (!done) && (low < high) )
    {
        tsch_size_t start = low + (high - low) / 2;
        while( (start > low) && (schema->names.buf[start - 1] != 0) ) start--;

        tsch_size_t end = start;
        while( (end < high) && (schema->names.buf[end] != 0) ) end++;
        if( end == high )
        {
            ok = false;
            done = true;
        }   // malformed table: string is not terminated
        else
        {
            int order = strcmp( name_x, (char*)&schema->names.buf[start] );
            if( order == 0 )
            {
                rv = start;
                done = true;
            }
            else if( order < 0 ) { high = start; }
            else { low = end + 1; }
        }
    }

    return rv;
}

tsch_size_t tsch_schema_str( const tsch_blob_t *strings, char *name_x, tsch_size_t name_len, tsch_size_t name_n )
{
    tsch_size_t rv = 0;
    bool ok = true;
    const uint8_t *source = NULL;
    const uint8_t *terminator = NULL;
    tsch_size_t source_len = 0;
    tsch_size_t copy_len = 0;
    if( ok ) { ok = (name_x != NULL) && (name_len > 0); }
    if( ok )
    {
        name_x[0] = 0;
        ok = (strings != NULL) && (strings->buf != NULL) && (name_n < strings->len);
    }
    if( ok )
    {
        source = &strings->buf[name_n];
        tsch_size_t available = strings->len - name_n;
        terminator = memchr( source, 0, available );
        ok = (terminator != NULL);
    }
    if( ok )
    {
        source_len = terminator - source;
        copy_len = (source_len < (name_len - 1)) ? source_len : (name_len - 1);
        memcpy( name_x, source, copy_len );
        name_x[copy_len] = 0;
        rv = source_len;
    }
    return rv;
}

bool tsch_flatrow_init( tsch_flatrow_t *row, tsch_schema_t *schema )
{
    bool rv = true;
    row->schema = schema;
    row->item = 0;
    row->name = 0;
    row->desc = 0;
    row->ntype = TSCH_NONE;
    row->sub = 0;
    row->next = 0;
    return rv;
}

bool tsch_flatrow_decode( tsch_flatrow_t *row, tsch_size_t idx )
{
    tsch_iter_t iter;
    tsch_blob_t rows;
    tsch_size_t encoded_type = TSCH_NOTHING;
    bool ok = (row != NULL) && (row->schema != NULL) && (idx < row->schema->rows.len);
    static const tsch_ntype_t schema_types[] = {
        TSCH_NONE, TSCH_FLAG, TSCH_BOOL, TSCH_UINT8, TSCH_UINT16, TSCH_UINT32, TSCH_UINT64,
        TSCH_SINT8, TSCH_SINT16, TSCH_SINT32, TSCH_SINT64, TSCH_FLOAT32, TSCH_FLOAT64,
        TSCH_UTF8, TSCH_BLOB, TSCH_COLLECTION, TSCH_VARIADIC
    };

    if( ok )
    {
        ok = tsch_blob_slice( &rows, &row->schema->rows, idx, row->schema->rows.len - idx ) != NULL;
    }
    if( ok )
    {
        (void)tsch_iter_init_input( &iter, rows );

        row->item = tsch_iter_decode_vluint( &iter );
        ok = (row->item != TSCH_NOTHING);
    }
    if( ok )
    {
        row->name = tsch_iter_decode_vluint( &iter );
        ok = (row->name != TSCH_NOTHING);
    }
    if( ok )
    {
        encoded_type = tsch_iter_decode_vluint( &iter );
        ok = (encoded_type != TSCH_NOTHING);
    }
    if( ok )
    {
        ok = (encoded_type < (sizeof(schema_types) / sizeof(schema_types[0])));
    }
    if( ok )
    {
        row->ntype = schema_types[encoded_type];
        row->sub = tsch_iter_decode_vluint( &iter );
        ok = (row->sub != TSCH_NOTHING);
    }
    if( ok )
    {
        row->next = tsch_iter_decode_vluint( &iter );
        ok = (row->next != TSCH_NOTHING);
    }
    if( (ok) && (row->schema->descriptions.buf != NULL) && (row->schema->descriptions.len > 0) )
    {
        row->desc = tsch_iter_decode_vluint( &iter );
        ok = (row->desc != TSCH_NOTHING);
    }

    return ok;
}

static bool tsch_flater_collection_has_previous_tag( tsch_flater_t *flat )
{
    tsch_iter_t scan = TSCH_ITER_INIT( flat->iter.blob );
    bool duplicate = false;
    while( (!duplicate) && tsch_iter_next( &scan ) && (scan.idx < flat->iter.idx) )
    {
        duplicate = (scan.tag == flat->iter.tag);
    }
    return duplicate;
}

bool tsch_flater_permissive_error_vcb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, va_list args )
{
    (void)flat;
    (void)reason;
    (void)args;
    return false;
}

bool tsch_flater_strict_error_vcb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, va_list args )
{
    bool veto = false;
    (void)args;
    if( (reason == TSCH_FLATER_SCHEMA_CLAMP_MIN) || (reason == TSCH_FLATER_SCHEMA_CLAMP_MAX) ||
        (reason == TSCH_FLATER_DESTINATION_CLAMP_MIN) || (reason == TSCH_FLATER_DESTINATION_CLAMP_MAX) ||
        (reason == TSCH_FLATER_SOURCE_TYPE_WIDER) || (reason == TSCH_FLATER_FLAG_FALSE_OMITTED) ||
        (reason == TSCH_FLATER_UNSAFE_WIRE_STRUCTURE) )
    {
        veto = true;
    }
    else if( reason == TSCH_FLATER_COLLECTION_TAG_CHECK ) { veto = tsch_flater_collection_has_previous_tag( flat ); }
    else { }
    return veto;
}

bool tsch_flater_permissive_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... )
{
    va_list args;
    va_start( args, reason );
    bool veto = tsch_flater_permissive_error_vcb( flat, reason, args );
    va_end( args );
    return veto;
}

bool tsch_flater_strict_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... )
{
    va_list args;
    va_start( args, reason );
    bool veto = tsch_flater_strict_error_vcb( flat, reason, args );
    va_end( args );
    return veto;
}

bool tsch_flater_init_input( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg, tsch_flater_error_cb_t error_cb )
{
    bool ok = (flat != NULL) && (schema != NULL) && (msg.buf != NULL) && (msg.len > 0);
    if( ok )
    {
        (void)tsch_iter_init_input( &flat->iter, msg );
        (void)tsch_flatrow_init( &flat->row, schema );
        flat->scope = 0;
        flat->idx = TSCH_NOTHING;
        flat->error_cb = error_cb != NULL ? error_cb : tsch_flater_permissive_error_cb;
        flat->root = flat;
        flat->has_errors = false;
        flat->largest_tag = 0;
    }
    return ok;
}

bool tsch_flater_init_output( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg, tsch_flater_error_cb_t error_cb )
{
    bool ok = tsch_flater_init_input( flat, schema, msg, error_cb );
    if( ok ) { ok = (tsch_iter_init_output( &flat->iter, msg ) != NULL); }
    if( ok ) { ok = (!tsch_iter_next( &flat->iter )) && tsch_iter_is_end( &flat->iter ); }
    return ok;
}

tsch_flater_t* tsch_flater_reset( tsch_flater_t *flat )
{
    tsch_flater_t *rv = flat;
    bool ok = (flat != NULL);
    if( ok )
    {
        flat->idx = TSCH_NOTHING;
        (void)tsch_flatrow_decode( &flat->row, flat->scope );
        (void)tsch_iter_reset( &flat->iter );
        flat->largest_tag = 0;
    }
    return rv;
}

tsch_flater_t* tsch_flater_reset_errors( tsch_flater_t *flat )
{
    if( (flat != NULL) && (flat->root != NULL) ) { flat->root->has_errors = false; }
    return flat;
}

bool tsch_flater_enter_scope( tsch_flater_t *scope, const tsch_flater_t *parent )
{
    tsch_flater_t child = { 0 };
    bool ok = (scope != NULL) && (parent != NULL) && (scope != parent) && (parent->idx != 0) &&
              (parent->idx != TSCH_NOTHING) && (parent->row.sub != 0) &&
              ((parent->row.ntype == TSCH_COLLECTION) || (parent->row.ntype == TSCH_VARIADIC));
    if( ok )
    {
        child = *parent;
        child.scope = parent->idx;
        child.idx = TSCH_NOTHING;
        child.largest_tag = 0;
    }
    if( (ok) && (child.iter.blob.buf != NULL) ) { ok = tsch_iter_enter_scope( &child.iter, &parent->iter ); }
    if( ok ) { *scope = child; }
    return ok;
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
    tsch_size_t item;
    tsch_flater_t *rv = flat;

    bool ok = (flat != NULL) && (initial != NULL) && (flat != initial);
    if( ok ) { *flat = *initial; }
    while( (ok) && ((item = va_arg( argptr, tsch_size_t )) > 0) )
    {
        bool descend = (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (flat->row.sub > 0);
        if( descend )
        {
            tsch_flater_t child = *flat;
            if(!tsch_flater_enter_scope( &child, flat ))
            {
                flat->idx = 0;
                break;
            }
            *flat = child;
        }

        //start from the beginning of scope
        ok = tsch_flatrow_decode( &flat->row, flat->scope );
        flat->idx = flat->row.sub;
        if( ok ) { ok = tsch_flatrow_decode( &flat->row, flat->idx ); }

        while( (ok) && (flat->idx > 0) && (flat->idx != TSCH_NOTHING) )
        {
            if( flat->row.name == item )
            {
                // the item was found from schema, find it from the binary too
                if( (flat->iter.blob.buf == NULL) || (tsch_iter_go_to_tag( &flat->iter, flat->row.item )) )
                {
                    break;
                }
                flat->idx = 0;
                break;
            }
            else
            {
                flat->idx = flat->row.next;
            }
            ok = tsch_flatrow_decode( &flat->row, flat->idx );
        }
    }

    va_end( argptr );

    return rv;
}

tsch_flater_t* tsch_flater_go_to_donotuse( tsch_flater_t *flat, const tsch_flater_t *initial, ... )
{
    va_list argptr;
    tsch_flater_t *rv = NULL;
    bool ok = (flat != NULL) && (initial != NULL) && (flat != initial);
    if( ok ) { rv = flat; }
    if( (ok) && (initial->idx == 0) )
    {
        *flat = *initial;
    }
    else if( ok )
    {
        va_start( argptr, initial );
        rv = v_tausch_flater_go_to( flat, initial, argptr );
    }
    else { }
    return rv;
}

static bool tsch_flater_prepare_output_end( tsch_flater_t *flat )
{
    bool ok = (flat != NULL) && (flat->iter.blob.buf != NULL);
    if( ok && tsch_iter_is_clean( &flat->iter ) ) { ok = (!tsch_iter_next( &flat->iter )) && tsch_iter_is_end( &flat->iter ); }
    if( ok ) { ok = tsch_iter_is_ok( &flat->iter ) && tsch_iter_is_end( &flat->iter ); }
    if( ok )
    {
        flat->idx = TSCH_NOTHING;
        ok = tsch_flatrow_decode( &flat->row, flat->scope );
    }
    return ok;
}

static bool ntype_is_uint( tsch_ntype_t typ );
static bool ntype_is_sint( tsch_ntype_t typ );
static bool ntype_is_float( tsch_ntype_t typ );

static uint8_t tsch_ntype_lc( tsch_ntype_t type )
{
    uint8_t lc = 0;
    if( (type == TSCH_BOOL) || ntype_is_uint( type ) || ntype_is_sint( type ) ) { lc = 1; }
    else if( ntype_is_float( type ) || (type == TSCH_UTF8) || (type == TSCH_BLOB) ) { lc = 2; }
    else if( (type == TSCH_COLLECTION) || (type == TSCH_VARIADIC) ) { lc = 3; }
    else { }
    return lc;
}

bool tsch_flater_next( tsch_flater_t *flat )
{
    bool ok = (flat != NULL);
    if( ok && (flat->iter.blob.buf == NULL) )
    {
        // we do not have binary iterator, only flat tree iteration
        if( flat->idx == TSCH_NOTHING )
        {
            // we have initiated iterator
            ok = tsch_flatrow_decode( &flat->row, flat->scope );
            flat->idx = flat->row.sub;
            if( ok ) { ok = tsch_flatrow_decode( &flat->row, flat->idx ); }
        }
        else if( flat->idx > 0 )
        {
            flat->idx = flat->row.next;
            ok = tsch_flatrow_decode( &flat->row, flat->idx );
        }
        else {}
        if( ok ) { ok = (flat->idx > 0) && (flat->idx != TSCH_NOTHING); }
    }
    // now if we iterate with binary message too, the approach is different
    else if( ok )
    {
        bool accepted = false;
        do
        {
            if( !tsch_iter_next( &flat->iter ) )
            {
                if( !tsch_iter_is_end( &flat->iter ) && (flat->error_cb != NULL) )
                {
                    if( flat->root != NULL ) { flat->root->has_errors = true; }
                    (void)flat->error_cb( flat, TSCH_FLATER_UNSAFE_WIRE_STRUCTURE );
                }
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

            if( (flat->idx == 0) || (flat->idx == TSCH_NOTHING) )
            {
                if( flat->root != NULL ) { flat->root->has_errors = true; }
                (void)flat->error_cb( flat, TSCH_FLATER_SCHEMA_UNKNOWN_ITEM );
            }
            else
            {
                tsch_flatrow_t scope_row;
                bool collection = tsch_flatrow_init( &scope_row, flat->row.schema ) && tsch_flatrow_decode( &scope_row, flat->scope ) && (scope_row.ntype == TSCH_COLLECTION);
                bool veto = false;
                if( (flat->iter.lc != tsch_ntype_lc( flat->row.ntype )) ||
                    (ntype_is_float( flat->row.ntype ) && (flat->iter.vlen != sizeof(float)) && (flat->iter.vlen != sizeof(double))) )
                {
                    if( flat->root != NULL ) { flat->root->has_errors = true; }
                    (void)flat->error_cb( flat, TSCH_FLATER_MALFORMED_ITEM );
                    flat->idx = 0;
                    veto = true;
                }
                else if( collection && (flat->iter.tag <= flat->largest_tag) )
                {
                    veto = flat->error_cb( flat, TSCH_FLATER_COLLECTION_TAG_CHECK );
                    if( veto && (flat->root != NULL) ) { flat->root->has_errors = true; }
                }
                if( collection && (flat->iter.tag > flat->largest_tag) ) { flat->largest_tag = flat->iter.tag; }
                accepted = !veto;
            }
        }
        while( !accepted && tsch_iter_is_ok( &flat->iter ) && !tsch_iter_is_end( &flat->iter ) );
        if( ok ) { ok = accepted && (flat->idx > 0) && (flat->idx != TSCH_NOTHING); }
    }
    return ok;
}

char* tsch_flater_tag_x( tsch_flater_t *flat )
{
    char *rv = NULL;
    bool ok = (flat != NULL) && (flat->row.schema != NULL);
    if( ok )
    {
        uint8_t *buf = flat->row.schema->names.buf;
        ok = (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (buf != NULL);
        if( ok ) { rv = (char*)buf + flat->row.name; }
    }
    return rv;
}

static bool ntype_is_numeric( tsch_ntype_t typ )
{
    return (typ == TSCH_BOOL) || ((typ >= TSCH_UINT8) && (typ <= TSCH_SINT64)) || (typ == TSCH_FLOAT32) || (typ == TSCH_FLOAT64);
}

static bool ntype_is_uint( tsch_ntype_t typ )
{
    return (typ >= TSCH_UINT8) && (typ <= TSCH_UINT64);
}

static bool ntype_is_sint( tsch_ntype_t typ )
{
    return (typ >= TSCH_SINT8) && (typ <= TSCH_SINT64);
}

static tsch_size_t ntype_int_len( tsch_ntype_t typ )
{
    tsch_size_t rv = 0;
    if( ntype_is_uint( typ ) ) { rv = (tsch_size_t)1 << (typ - TSCH_UINT8); }
    else if( ntype_is_sint( typ ) ) { rv = (tsch_size_t)1 << (typ - TSCH_SINT8); }
    else { }
    return rv;
}

static uint64_t ntype_uint_max( tsch_ntype_t typ )
{
    tsch_size_t len = ntype_int_len( typ );
    return len == sizeof(uint64_t) ? UINT64_MAX : (UINT64_C(1) << (len * 8)) - 1;
}

static int64_t ntype_sint_min( tsch_ntype_t typ )
{
    tsch_size_t len = ntype_int_len( typ );
    return len == sizeof(int64_t) ? INT64_MIN : -(INT64_C(1) << (len * 8 - 1));
}

static int64_t ntype_sint_max( tsch_ntype_t typ )
{
    tsch_size_t len = ntype_int_len( typ );
    return len == sizeof(int64_t) ? INT64_MAX : (INT64_C(1) << (len * 8 - 1)) - 1;
}

static bool valconv( tsch_ntype_t totyp, uint8_t *to, tsch_size_t tolen, tsch_ntype_t fromtyp, uint8_t *from, tsch_size_t fromlen );
static bool valconv_store_float( uint8_t *to, tsch_size_t tolen, double value );
static bool ntype_is_float( tsch_ntype_t typ );

static bool tsch_flater_report_uint( tsch_flater_t *flat, tsch_flater_error_reason_t reason, tsch_ntype_t peer_type, uint64_t original )
{
    if( flat->root != NULL ) { flat->root->has_errors = true; }
    return flat->error_cb( flat, reason, peer_type, original );
}

static bool tsch_flater_report_sint( tsch_flater_t *flat, tsch_flater_error_reason_t reason, tsch_ntype_t peer_type, int64_t original )
{
    if( flat->root != NULL ) { flat->root->has_errors = true; }
    return flat->error_cb( flat, reason, peer_type, original );
}

static bool tsch_flater_report_float( tsch_flater_t *flat, tsch_flater_error_reason_t reason, tsch_ntype_t peer_type, double original )
{
    if( flat->root != NULL ) { flat->root->has_errors = true; }
    return flat->error_cb( flat, reason, peer_type, original );
}

static bool tsch_flater_read_uint_value( tsch_flater_t *flat, tsch_ntype_t destination_type, uint8_t *destination, tsch_size_t destination_len, uint64_t original )
{
    bool ok = true;
    bool veto = false;
    uint64_t value = original;
    if( destination_type == TSCH_BOOL )
    {
        bool output = (value != 0);
        memcpy( destination, &output, sizeof(output) );
    }
    else if( ntype_is_uint( destination_type ) )
    {
        uint64_t schema_max = ntype_uint_max( flat->row.ntype );
        uint64_t destination_max = ntype_uint_max( destination_type );
        uint64_t maximum = schema_max <= destination_max ? schema_max : destination_max;
        if( value > maximum )
        {
            tsch_flater_error_reason_t reason = schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX;
            value = maximum;
            veto = tsch_flater_report_uint( flat, reason, destination_type, original );
        }
        memcpy( destination, &value, destination_len );
    }
    else if( ntype_is_sint( destination_type ) )
    {
        uint64_t schema_max = ntype_uint_max( flat->row.ntype );
        uint64_t destination_max = (uint64_t)ntype_sint_max( destination_type );
        uint64_t maximum = schema_max <= destination_max ? schema_max : destination_max;
        if( value > maximum )
        {
            tsch_flater_error_reason_t reason = schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX;
            value = maximum;
            veto = tsch_flater_report_uint( flat, reason, destination_type, original );
        }
        int64_t output = (int64_t)value;
        memcpy( destination, &output, destination_len );
    }
    else { ok = valconv( destination_type, destination, destination_len, TSCH_UINT64, (uint8_t*)&original, sizeof(original) ); }
    return ok && !veto;
}

static bool tsch_flater_read_sint_value( tsch_flater_t *flat, tsch_ntype_t destination_type, uint8_t *destination, tsch_size_t destination_len, int64_t original )
{
    bool ok = true;
    bool veto = false;
    int64_t value = original;
    if( destination_type == TSCH_BOOL )
    {
        bool output = (value != 0);
        memcpy( destination, &output, sizeof(output) );
    }
    else if( ntype_is_uint( destination_type ) )
    {
        int64_t schema_min = ntype_sint_min( flat->row.ntype );
        uint64_t schema_max = (uint64_t)ntype_sint_max( flat->row.ntype );
        uint64_t destination_max = ntype_uint_max( destination_type );
        if( value < 0 )
        {
            value = 0;
            veto = tsch_flater_report_sint( flat, schema_min >= 0 ? TSCH_FLATER_SCHEMA_CLAMP_MIN : TSCH_FLATER_DESTINATION_CLAMP_MIN, destination_type, original );
        }
        else if( (uint64_t)value > (schema_max <= destination_max ? schema_max : destination_max) )
        {
            uint64_t maximum = schema_max <= destination_max ? schema_max : destination_max;
            value = (int64_t)maximum;
            veto = tsch_flater_report_sint( flat, schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX, destination_type, original );
        }
        uint64_t output = (uint64_t)value;
        memcpy( destination, &output, destination_len );
    }
    else if( ntype_is_sint( destination_type ) )
    {
        int64_t schema_min = ntype_sint_min( flat->row.ntype );
        int64_t schema_max = ntype_sint_max( flat->row.ntype );
        int64_t destination_min = ntype_sint_min( destination_type );
        int64_t destination_max = ntype_sint_max( destination_type );
        int64_t minimum = schema_min >= destination_min ? schema_min : destination_min;
        int64_t maximum = schema_max <= destination_max ? schema_max : destination_max;
        if( value < minimum )
        {
            value = minimum;
            veto = tsch_flater_report_sint( flat, schema_min >= destination_min ? TSCH_FLATER_SCHEMA_CLAMP_MIN : TSCH_FLATER_DESTINATION_CLAMP_MIN, destination_type, original );
        }
        else if( value > maximum )
        {
            value = maximum;
            veto = tsch_flater_report_sint( flat, schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX, destination_type, original );
        }
        else { }
        memcpy( destination, &value, destination_len );
    }
    else { ok = valconv( destination_type, destination, destination_len, TSCH_SINT64, (uint8_t*)&original, sizeof(original) ); }
    return ok && !veto;
}

static bool tsch_flater_read_float_value( tsch_flater_t *flat, tsch_ntype_t destination_type, uint8_t *destination, tsch_size_t destination_len, double original )
{
    bool ok = !isnan( original );
    bool veto = false;
    double schema_min = flat->row.ntype == TSCH_FLOAT32 ? -(double)FLT_MAX : -DBL_MAX;
    double schema_max = flat->row.ntype == TSCH_FLOAT32 ? (double)FLT_MAX : DBL_MAX;
    double value = original;
    if( ok && (destination_type == TSCH_BOOL) )
    {
        bool output = (value != 0.0);
        memcpy( destination, &output, sizeof(output) );
    }
    else if( ok && ntype_is_uint( destination_type ) )
    {
        double destination_min = 0.0;
        double destination_max = (double)ntype_uint_max( destination_type );
        double minimum = schema_min >= destination_min ? schema_min : destination_min;
        double maximum = schema_max <= destination_max ? schema_max : destination_max;
        value = trunc( value );
        if( value < minimum )
        {
            value = minimum;
            veto = tsch_flater_report_float( flat, schema_min >= destination_min ? TSCH_FLATER_SCHEMA_CLAMP_MIN : TSCH_FLATER_DESTINATION_CLAMP_MIN, destination_type, original );
        }
        else if( (value > maximum) || ((destination_type == TSCH_UINT64) && (value >= 0x1p64)) )
        {
            value = maximum;
            veto = tsch_flater_report_float( flat, schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX, destination_type, original );
        }
        else { }
        uint64_t output = ((destination_type == TSCH_UINT64) && (value >= (double)UINT64_MAX)) ? UINT64_MAX : (uint64_t)value;
        memcpy( destination, &output, destination_len );
    }
    else if( ok && ntype_is_sint( destination_type ) )
    {
        double destination_min = (double)ntype_sint_min( destination_type );
        double destination_max = (double)ntype_sint_max( destination_type );
        double minimum = schema_min >= destination_min ? schema_min : destination_min;
        double maximum = schema_max <= destination_max ? schema_max : destination_max;
        value = trunc( value );
        if( value < minimum )
        {
            value = minimum;
            veto = tsch_flater_report_float( flat, schema_min >= destination_min ? TSCH_FLATER_SCHEMA_CLAMP_MIN : TSCH_FLATER_DESTINATION_CLAMP_MIN, destination_type, original );
        }
        else if( (value > maximum) || ((destination_type == TSCH_SINT64) && (value >= 0x1p63)) )
        {
            value = maximum;
            veto = tsch_flater_report_float( flat, schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX, destination_type, original );
        }
        else { }
        int64_t output = (destination_type == TSCH_SINT64) && (value <= (double)INT64_MIN) ? INT64_MIN :
            (destination_type == TSCH_SINT64) && (value >= (double)INT64_MAX) ? INT64_MAX : (int64_t)value;
        memcpy( destination, &output, destination_len );
    }
    else if( ok && ntype_is_float( destination_type ) )
    {
        double destination_min = destination_type == TSCH_FLOAT32 ? -(double)FLT_MAX : -DBL_MAX;
        double destination_max = destination_type == TSCH_FLOAT32 ? (double)FLT_MAX : DBL_MAX;
        double minimum = schema_min >= destination_min ? schema_min : destination_min;
        double maximum = schema_max <= destination_max ? schema_max : destination_max;
        if( value < minimum )
        {
            value = minimum;
            veto = tsch_flater_report_float( flat, schema_min >= destination_min ? TSCH_FLATER_SCHEMA_CLAMP_MIN : TSCH_FLATER_DESTINATION_CLAMP_MIN, destination_type, original );
        }
        else if( value > maximum )
        {
            value = maximum;
            veto = tsch_flater_report_float( flat, schema_max <= destination_max ? TSCH_FLATER_SCHEMA_CLAMP_MAX : TSCH_FLATER_DESTINATION_CLAMP_MAX, destination_type, original );
        }
        else { }
        ok = valconv_store_float( destination, destination_len, value );
    }
    else { ok = false; }
    return ok && !veto;
}

static bool ntype_is_float( tsch_ntype_t typ )
{
    return (typ == TSCH_FLOAT32) || (typ == TSCH_FLOAT64);
}

static tsch_size_t ntype_float_len( tsch_ntype_t typ )
{
    return typ == TSCH_FLOAT32 ? sizeof(float) : typ == TSCH_FLOAT64 ? sizeof(double) : 0;
}

static bool valconv_load_uint( uint64_t *value, const uint8_t *from, tsch_size_t fromlen )
{
    bool ok = (fromlen > 0) && (fromlen <= sizeof(*value));
    if( ok )
    {
        *value = 0;
        memcpy( value, from, fromlen );
    }
    return ok;
}

static bool valconv_load_sint( int64_t *value, const uint8_t *from, tsch_size_t fromlen )
{
    bool ok = (fromlen > 0) && (fromlen <= sizeof(*value));
    uint64_t bits = 0;
    if( ok )
    {
        memcpy( &bits, from, fromlen );
        if( (fromlen < sizeof(bits)) && (from[fromlen - 1] & 0x80) ) bits |= UINT64_MAX << (fromlen * 8);
        memcpy( value, &bits, sizeof(*value) );
    }
    return ok;
}

static bool valconv_store_uint( uint8_t *to, tsch_size_t tolen, uint64_t value )
{
    bool ok = (tolen > 0) && (tolen <= sizeof(value));
    if( ok && (tolen < sizeof(value)) ) { ok = (value < (UINT64_C(1) << (tolen * 8))); }
    if( ok ) { memcpy( to, &value, tolen ); }
    return ok;
}

static bool valconv_store_sint( uint8_t *to, tsch_size_t tolen, int64_t value )
{
    bool ok = (tolen > 0) && (tolen <= sizeof(value));
    if( ok && (tolen < sizeof(value)) )
    {
        uint8_t bits = tolen * 8;
        int64_t limit = INT64_C(1) << (bits - 1);
        ok = (value >= -limit) && (value < limit);
    }
    if( ok ) { memcpy( to, &value, tolen ); }
    return ok;
}

static bool valconv_load_float( double *value, const uint8_t *from, tsch_size_t fromlen )
{
    bool ok = false;
    if( fromlen == sizeof(float) )
    {
        float input;
        memcpy( &input, from, sizeof(input) );
        *value = input;
        ok = true;
    }
    else if( fromlen == sizeof(double) )
    {
        memcpy( value, from, sizeof(*value) );
        ok = true;
    }
    else { }
    return ok;
}

static bool valconv_store_float( uint8_t *to, tsch_size_t tolen, double value )
{
    bool ok = false;
    if( !isnan( value ) && (tolen == sizeof(float)) )
    {
        float output = value >= FLT_MAX ? FLT_MAX : value <= -FLT_MAX ? -FLT_MAX : (float)value;
        ok = isfinite( output ) && (isinf( value ) || (trunc( (double)output ) == trunc( value )));
        if( ok ) { memcpy( to, &output, sizeof(output) ); }
    }
    else if( !isnan( value ) && (tolen == sizeof(double)) )
    {
        if( value >= DBL_MAX ) { value = DBL_MAX; }
        else if( value <= -DBL_MAX ) { value = -DBL_MAX; }
        else { }
        memcpy( to, &value, sizeof(value) );
        ok = true;
    }
    else { }
    return ok;
}

static bool valconv_store_uint_float( uint8_t *to, tsch_size_t tolen, uint64_t value )
{
    bool ok = false;
    if( tolen == sizeof(float) )
    {
        float output = value > FLT_MAX ? FLT_MAX : (float)value;
        memcpy( to, &output, sizeof(output) );
        ok = true;
    }
    else if( tolen == sizeof(double) )
    {
        double output = (double)value;
        memcpy( to, &output, sizeof(output) );
        ok = true;
    }
    else { }
    return ok;
}

static bool valconv_store_sint_float( uint8_t *to, tsch_size_t tolen, int64_t value )
{
    bool ok = false;
    if( tolen == sizeof(float) )
    {
        float output = value > FLT_MAX ? FLT_MAX : value < -FLT_MAX ? -FLT_MAX : (float)value;
        memcpy( to, &output, sizeof(output) );
        ok = true;
    }
    else if( tolen == sizeof(double) )
    {
        double output = (double)value;
        memcpy( to, &output, sizeof(output) );
        ok = true;
    }
    else { }
    return ok;
}

static bool valconv( tsch_ntype_t totyp, uint8_t *to, tsch_size_t tolen, tsch_ntype_t fromtyp, uint8_t *from,
    tsch_size_t fromlen )
{
    uint8_t result[8] = { 0 };
    bool converted = false;
    bool ok = (to != NULL) && (from != NULL) && (fromlen > 0) && (tolen > 0) && (fromlen <= 8) && (tolen <= 8);

    if( ok ) { ok = (ntype_is_numeric( fromtyp )) && (ntype_is_numeric( totyp )); }
    if( ok ) { ok = !((fromtyp == TSCH_BOOL) && (fromlen != sizeof(bool))) && !((totyp == TSCH_BOOL) && (tolen != sizeof(bool))); }

    if( ok && (fromtyp == TSCH_BOOL) )
    {
        bool value;
        memcpy( &value, from, sizeof(value) );
        if( totyp == TSCH_BOOL )
        {
            memcpy( result, &value, sizeof(value) );
            converted = true;
        }
        else if( ntype_is_uint( totyp ) ) { converted = valconv_store_uint( result, tolen, value ? 1 : 0 ); }
        else if( ntype_is_sint( totyp ) ) { converted = valconv_store_sint( result, tolen, value ? 1 : 0 ); }
        else if( ntype_is_float( totyp ) ) { converted = valconv_store_uint_float( result, tolen, value ? 1 : 0 ); }
        else { }
    }
    else if( ok && ntype_is_uint( fromtyp ) )
    {
        uint64_t value;
        ok = valconv_load_uint( &value, from, fromlen );
        if( !ok ) { }
        else if( totyp == TSCH_BOOL )
        {
            bool output = value != 0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( ntype_is_uint( totyp ) ) { converted = valconv_store_uint( result, tolen, value ); }
        else if( ntype_is_sint( totyp ) )
        {
            ok = (value <= INT64_MAX);
            converted = valconv_store_sint( result, tolen, (int64_t)value );
        }
        else if( ntype_is_float( totyp ) ) { converted = valconv_store_uint_float( result, tolen, value ); }
        else { }
    }
    else if( ok && ntype_is_sint( fromtyp ) )
    {
        int64_t value;
        ok = valconv_load_sint( &value, from, fromlen );
        if( ok && (totyp == TSCH_BOOL) )
        {
            bool output = value != 0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( ok && ntype_is_uint( totyp ) )
        {
            ok = (value >= 0);
            converted = valconv_store_uint( result, tolen, (uint64_t)value );
        }
        else if( ntype_is_sint( totyp ) ) { converted = valconv_store_sint( result, tolen, value ); }
        else if( ntype_is_float( totyp ) ) { converted = valconv_store_sint_float( result, tolen, value ); }
        else { }
    }
    else if( ok && ntype_is_float( fromtyp ) )
    {
        double value;
        ok = valconv_load_float( &value, from, fromlen );
        if( ok && !converted && (totyp == TSCH_BOOL) )
        {
            bool output = value != 0.0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( ok && !converted && ntype_is_uint( totyp ) )
        {
            ok = isfinite( value ) && (value >= 0.0) && (value < 0x1p64);
            if( ok )
            {
                uint64_t output = (uint64_t)value;
                converted = valconv_store_uint( result, tolen, output );
            }
        }
        else if( ok && !converted && ntype_is_sint( totyp ) )
        {
            ok = isfinite( value ) && (value >= -0x1p63) && (value < 0x1p63);
            if( ok )
            {
                int64_t output = (int64_t)value;
                converted = valconv_store_sint( result, tolen, output );
            }
        }
        else if( ok && !converted && ntype_is_float( totyp ) ) { converted = valconv_store_float( result, tolen, value ); }
        else { }
    }
    else { }

    ok = ok && converted;
    if( ok ) { memcpy( to, result, tolen ); }
    return ok;
}

static bool tsch_flater_convert_write_integer( tsch_flater_t *flat, tsch_ntype_t source_type, const uint8_t *source, tsch_size_t source_len, uint8_t *result )
{
    bool ok = (source != NULL) && (result != NULL);
    bool veto = false;
    tsch_size_t schema_len = ntype_int_len( flat->row.ntype );
    if( ok && ntype_is_uint( source_type ) )
    {
        uint64_t original = 0;
        ok = valconv_load_uint( &original, source, source_len );
        uint64_t value = original;
        uint64_t maximum = ntype_is_uint( flat->row.ntype ) ? ntype_uint_max( flat->row.ntype ) : (uint64_t)ntype_sint_max( flat->row.ntype );
        if( ok && (value > maximum) )
        {
            value = maximum;
            veto = tsch_flater_report_uint( flat, TSCH_FLATER_SCHEMA_CLAMP_MAX, source_type, original );
        }
        else if( ok && (source_len > schema_len) ) { veto = tsch_flater_report_uint( flat, TSCH_FLATER_SOURCE_TYPE_WIDER, source_type, original ); }
        else { }
        if( ok && ntype_is_uint( flat->row.ntype ) ) { memcpy( result, &value, schema_len ); }
        else if( ok )
        {
            int64_t output = (int64_t)value;
            memcpy( result, &output, schema_len );
        }
        else { }
    }
    else if( ok && ntype_is_sint( source_type ) )
    {
        int64_t original = 0;
        ok = valconv_load_sint( &original, source, source_len );
        int64_t value = original;
        if( ntype_is_uint( flat->row.ntype ) )
        {
            uint64_t maximum = ntype_uint_max( flat->row.ntype );
            if( ok && (value < 0) )
            {
                value = 0;
                veto = tsch_flater_report_sint( flat, TSCH_FLATER_SCHEMA_CLAMP_MIN, source_type, original );
            }
            else if( ok && ((uint64_t)value > maximum) )
            {
                value = (int64_t)maximum;
                veto = tsch_flater_report_sint( flat, TSCH_FLATER_SCHEMA_CLAMP_MAX, source_type, original );
            }
            else if( ok && (source_len > schema_len) ) { veto = tsch_flater_report_sint( flat, TSCH_FLATER_SOURCE_TYPE_WIDER, source_type, original ); }
            else { }
            uint64_t output = (uint64_t)value;
            if( ok ) { memcpy( result, &output, schema_len ); }
        }
        else
        {
            int64_t minimum = ntype_sint_min( flat->row.ntype );
            int64_t maximum = ntype_sint_max( flat->row.ntype );
            if( ok && (value < minimum) )
            {
                value = minimum;
                veto = tsch_flater_report_sint( flat, TSCH_FLATER_SCHEMA_CLAMP_MIN, source_type, original );
            }
            else if( ok && (value > maximum) )
            {
                value = maximum;
                veto = tsch_flater_report_sint( flat, TSCH_FLATER_SCHEMA_CLAMP_MAX, source_type, original );
            }
            else if( ok && (source_len > schema_len) ) { veto = tsch_flater_report_sint( flat, TSCH_FLATER_SOURCE_TYPE_WIDER, source_type, original ); }
            else { }
            if( ok ) { memcpy( result, &value, schema_len ); }
        }
    }
    else if( ok && ntype_is_float( source_type ) )
    {
        double original = 0;
        ok = valconv_load_float( &original, source, source_len ) && !isnan( original );
        double minimum = ntype_is_uint( flat->row.ntype ) ? 0.0 : (double)ntype_sint_min( flat->row.ntype );
        double maximum = ntype_is_uint( flat->row.ntype ) ? (double)ntype_uint_max( flat->row.ntype ) : (double)ntype_sint_max( flat->row.ntype );
        double value = trunc( original );
        if( ok && (value < minimum) )
        {
            value = minimum;
            veto = tsch_flater_report_float( flat, TSCH_FLATER_SCHEMA_CLAMP_MIN, source_type, original );
        }
        else if( ok && (value > maximum) )
        {
            value = maximum;
            veto = tsch_flater_report_float( flat, TSCH_FLATER_SCHEMA_CLAMP_MAX, source_type, original );
        }
        else { }
        if( ok && ntype_is_uint( flat->row.ntype ) )
        {
            uint64_t output = (uint64_t)value;
            memcpy( result, &output, schema_len );
        }
        else if( ok )
        {
            int64_t output = (int64_t)value;
            memcpy( result, &output, schema_len );
        }
        else { }
    }
    else if( ok && (source_type == TSCH_BOOL) )
    {
        bool value = false;
        memcpy( &value, source, sizeof(value) );
        if( ntype_is_uint( flat->row.ntype ) )
        {
            uint64_t output = value ? 1 : 0;
            memcpy( result, &output, schema_len );
        }
        else
        {
            int64_t output = value ? 1 : 0;
            memcpy( result, &output, schema_len );
        }
    }
    else { ok = false; }
    return ok && !veto;
}

static bool v_tsch_flater_read_any( tsch_flater_t *flat, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len, tsch_size_t *value_len, va_list argptr )
{
    bool rv = false;
    bool ok = (flat != NULL);
    // go to position if indexes are provided
    tsch_flater_t fl;
    if( ok ) { ok = (v_tausch_flater_go_to( &fl, flat, argptr ) != NULL); }

    if( ok && (fl.idx == 0) && (fl.row.ntype == TSCH_FLAG) && ntype_is_numeric( typ ) )
    {
        bool value = false;
        rv = valconv( typ, buf, len, TSCH_BOOL, (uint8_t*)&value, sizeof(value) );
    }
    if( ok ) { ok = (fl.idx != 0); }   // finding the item has failed, nothing to read

    // now we are in position for reading
    if( ok && (((fl.row.ntype == TSCH_BLOB) || (fl.row.ntype == TSCH_UTF8)) && (typ == TSCH_BLOB)) )
    {
        // using BLOB read method
        tsch_blob_t tmp = { .buf = buf, .len = len };
        rv = tsch_iter_read_blob( &fl.iter, &tmp );
        if( rv && (value_len != NULL) ) { *value_len = tmp.len; }
    }
    else if( ok && ntype_is_uint( fl.row.ntype ) )
    {
        uint64_t res = 0;
        (void)tsch_iter_reset_status( &fl.iter );
        if( tsch_iter_read_uint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) { rv = tsch_flater_read_uint_value( &fl, typ, buf, len, res ); }
        else if( (fl.iter.status & TSCH_ITER_MALFORMED) != 0 )
        {
            if( fl.root != NULL ) { fl.root->has_errors = true; }
            (void)fl.error_cb( &fl, TSCH_FLATER_MALFORMED_ITEM );
        }
        else { }
    }
    else if( ok && ntype_is_sint( fl.row.ntype ) )
    {
        int64_t res = 0;
        (void)tsch_iter_reset_status( &fl.iter );
        if( tsch_iter_read_sint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) { rv = tsch_flater_read_sint_value( &fl, typ, buf, len, res ); }
        else if( (fl.iter.status & TSCH_ITER_MALFORMED) != 0 )
        {
            if( fl.root != NULL ) { fl.root->has_errors = true; }
            (void)fl.error_cb( &fl, TSCH_FLATER_MALFORMED_ITEM );
        }
        else { }
    }
    else if( ok && ntype_is_float( fl.row.ntype ) )
    {
        tsch_size_t vlen = tsch_iter_vlen( &fl.iter );
        uint64_t res = 0;
        if( (vlen > sizeof(res)) || (!tsch_iter_read_typX( &fl.iter, (uint8_t*)&res, vlen )) ) { rv = false; }
        else
        {
            double original = 0;
            if( valconv_load_float( &original, (uint8_t*)&res, vlen ) ) { rv = tsch_flater_read_float_value( &fl, typ, buf, len, original ); }
        }
    }
    else if( ok && (fl.row.ntype == TSCH_BOOL) )
    {
        // read out TSCH_BOOL-s, make type conversion if needed
        uint64_t res = 0;
        if( !tsch_iter_read_bool( &fl.iter, (bool*)&res ) ) { rv = false; }
        else if( valconv( typ, buf, len, fl.row.ntype, (uint8_t*)&res, sizeof(bool) ) )
        {
            rv = true;
        }
        else { }
    }
    else if( ok && (fl.row.ntype == TSCH_FLAG) && (fl.iter.lc == 0) )
    {
        bool res = true;
        if( valconv( typ, buf, len, TSCH_BOOL, (uint8_t*)&res, sizeof(res) ) ) { rv = true; }
        else { }
    }
    else if( ok ) { rv = false; }   // we do not know how to read such thing
    else { }

    return rv;
}

bool tsch_flater_read_any( tsch_flater_t *flat, tsch_ntype_t typ, uint8_t *buf, tsch_size_t len, ... )
{
    va_list argptr;
    bool rv = false;
    bool ok = (flat != NULL) && (flat->idx != 0) && (flat->iter.blob.buf != NULL);

    if( ok )
    {
        va_start( argptr, len );
        rv = v_tsch_flater_read_any( flat, typ, buf, len, NULL, argptr );
        va_end( argptr );
    }

    return rv;
}

bool tsch_flater_read_blob( tsch_flater_t *flat, tsch_blob_t *blob, ... )
{
    va_list argptr;
    bool rv = false;
    bool ok = (flat != NULL) && (flat->idx != 0) && (flat->iter.blob.buf != NULL) && (blob != NULL);
    tsch_size_t value_len = 0;

    if( ok )
    {
        va_start( argptr, blob );
        rv = v_tsch_flater_read_any( flat, TSCH_BLOB, blob->buf, blob->len, &value_len, argptr );
        va_end( argptr );
    }
    if( rv ) { blob->len = value_len; }

    return rv;
}

bool tsch_flater_write_any( tsch_flater_t *flat, tsch_size_t nam, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len )
{
    bool rv = false;
    bool ok = (flat != NULL) && (flat->iter.blob.buf != NULL);

    tsch_flater_t initial = { 0 };
    if( ok ) { initial = *flat; }
    if( ok ) { ok = tsch_flater_prepare_output_end( &initial ); }

    tsch_blob_t message = initial.iter.blob;
    initial.iter.blob.buf = NULL;
    tsch_flater_t fl;
    if( ok ) { ok = (tsch_flater_go_to( &fl, &initial, nam ) != NULL); }
    if( ok ) { fl.iter.blob = message; }

    if( ok ) { ok = (fl.idx != 0); }   // failed to find location for writing

    //analyze the method we need to handle
    if( ok && ((typ == TSCH_BLOB) || (typ == TSCH_UTF8)) )
    {
        if( (fl.row.ntype == TSCH_BLOB) || (fl.row.ntype == TSCH_UTF8) )
        {
            tsch_blob_t tmp = { .buf = buf, .len = len };
            rv = tsch_iter_write_blob( &fl.iter, fl.row.item, &tmp );
        }
        else
        {
            ok = false;   // illegal write possibility
        }
    }
    else if( ok && ntype_is_numeric( typ ) )
    {
        uint8_t result[8] = { 0 };
        if( fl.row.ntype == TSCH_FLAG )
        {
            bool value = false;
            ok = (buf != NULL) && valconv( TSCH_BOOL, (uint8_t*)&value, sizeof(value), typ, buf, len );
            if( ok && value )
            {
                rv = tsch_iter_write_flag( &fl.iter, fl.row.item );
                ok = false;
            }
            else if( ok )
            {
                if( fl.root != NULL ) { fl.root->has_errors = true; }
                rv = !fl.error_cb( &fl, TSCH_FLATER_FLAG_FALSE_OMITTED );
                ok = false;
            }
            else { }
        }
        if( ok && (fl.row.ntype != TSCH_FLAG) ) { ok = ntype_is_numeric( fl.row.ntype ); }
        tsch_size_t tolen = fl.row.ntype == TSCH_BOOL ? sizeof(bool) :
            ntype_is_float( fl.row.ntype ) ? ntype_float_len( fl.row.ntype ) : ntype_int_len( fl.row.ntype );

        if( ok && (tolen == 0) )
        {
            // No simple-TLV numeric type has a zero-sized representation.
            if( fl.row.ntype != TSCH_BOOL )
            {
                ok = false;   // disabled combination
            }
            else
            {
                // go through conversion
                if( buf != NULL ) { ok = valconv( TSCH_BOOL, result, 1, typ, buf, len ); }
                else { result[0] = (uint8_t)true; }
                if( ok )
                {
                    rv = tsch_iter_write_bool( &fl.iter, fl.row.item, buf ? (bool*)result : (bool*)NULL );
                    ok = false;
                }
            }
        }
        if( (ok) && (tolen > 0) )
        {
            ok = (len > 0);
        }
        if( (ok) && (buf == NULL) )
        {
            // writing cleared field
            if( ntype_is_float( fl.row.ntype ) )
            {
                rv = tsch_iter_write_typX( &fl.iter, fl.row.item, NULL, tolen );
            }
            ok = false; // writing a cleared non-float field is not supported
        }
        if( ok )
        {
            // go through conversion
            bool converted = false;
            if( ntype_is_uint( fl.row.ntype ) || ntype_is_sint( fl.row.ntype ) ) { converted = tsch_flater_convert_write_integer( &fl, typ, buf, len, result ); }
            else
            {
                converted = valconv( fl.row.ntype, result, tolen, typ, buf, len );
                if( converted && (typ == TSCH_FLOAT64) && (fl.row.ntype == TSCH_FLOAT32) ) { converted = !tsch_flater_report_float( &fl, TSCH_FLATER_SOURCE_TYPE_WIDER, typ, *(double*)buf ); }
            }
            ok = converted;
        }
        if( ok && ntype_is_uint( fl.row.ntype ) )
        {
            uint64_t value = 0;
            tsch_size_t write_idx = fl.iter.idx;
            memcpy( &value, result, tolen );
            (void)write_idx;
            rv = tsch_iter_write_uint( &fl.iter, fl.row.item, value );
        }
        if( ok && ntype_is_sint( fl.row.ntype ) )
        {
            int64_t value = result[tolen - 1] & 0x80 ? -1 : 0;
            tsch_size_t write_idx = fl.iter.idx;
            memcpy( &value, result, tolen );
            (void)write_idx;
            rv = tsch_iter_write_sint( &fl.iter, fl.row.item, value );
        }
        if( ok && (fl.row.ntype == TSCH_BOOL) )
        {
            bool value = result[0] != 0;
            rv = tsch_iter_write_bool( &fl.iter, fl.row.item, &value );
        }
        if( ok && ntype_is_float( fl.row.ntype ) )
        {
            rv = tsch_iter_write_typX( &fl.iter, fl.row.item, result, tolen );
        }
    }
    else { }

    if( rv )
    {
        bool root_has_errors = (flat->root != NULL) && flat->root->has_errors;
        initial.iter = fl.iter;
        initial.iter.blob = message;
        ok = tsch_flater_prepare_output_end( &initial );
        if( ok )
        {
            *flat = initial;
            if( flat->root != NULL ) { flat->root->has_errors = flat->root->has_errors || root_has_errors; }
        }
        else { rv = false; }
    }

    return rv;
}

bool tsch_flater_write_blob( tsch_flater_t *flat, tsch_size_t nam, tsch_blob_t *blob )
{
    return tsch_flater_write_any( flat, nam, TSCH_BLOB, blob->buf, blob->len );
}

bool tsch_flater_write_str( tsch_flater_t *flat, tsch_size_t nam, char *str )
{
    return tsch_flater_write_any( flat, nam, TSCH_UTF8, (uint8_t*)str, strnlen( str, flat->iter.blob.len ) );
}

bool tsch_flater_write_scope( tsch_flater_t *flat, tsch_size_t nam, tsch_flater_scope_writer_f writer )
{
    bool rv = (flat != NULL) && (writer != NULL);
    bool changed = false;
    tsch_flater_t child = { 0 };
    tsch_flater_t scope_item = { 0 };
    tsch_blob_t message = { 0 };
    tsch_size_t append_idx = 0;

    if( rv ) { child = *flat; }
    if( rv ) { rv = tsch_flater_prepare_output_end( &child ); }
    if( rv )
    {
        append_idx = child.iter.idx;
        message = child.iter.blob;
        child.iter.blob.buf = NULL;
        rv = (tsch_flater_go_to( &scope_item, &child, nam ) != NULL);
    }
    if( rv ) { rv = (scope_item.idx != 0) && (scope_item.idx != TSCH_NOTHING) && (scope_item.row.name == nam) && (scope_item.row.sub != 0); }
    if( rv )
    {
        scope_item.iter.blob = message;
        rv = tsch_iter_write_scope( &scope_item.iter, scope_item.row.item );
        changed = rv;
    }
    if( rv ) { rv = tsch_flater_enter_scope( &child, &scope_item ); }
    if( rv ) { rv = tsch_flater_prepare_output_end( &child ); }
    if( rv ) { rv = writer( &child ); }
    if( rv ) { rv = tsch_flater_prepare_output_end( &child ); }
    if( rv ) { rv = tsch_iter_write_end( &child.iter, &scope_item.iter ); }
    if( rv ) { rv = tsch_flater_prepare_output_end( &scope_item ); }

    if( (!rv) && changed ) { message.buf[append_idx] = 0; }
    if( rv )
    {
        bool root_has_errors = (flat->root != NULL) && flat->root->has_errors;
        *flat = scope_item;
        if( flat->root != NULL ) { flat->root->has_errors = flat->root->has_errors || root_has_errors; }
    }
    return rv;
}
