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
#include <stdarg.h>

bool tsch_schema_init( tsch_schema_t *schema, tsch_blob_t tlv )
{
    tsch_iter_t iter;
    bool rv = true;

    (void)tsch_iter_init( &iter, tlv );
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
        TSCH_NONE, TSCH_FLAG, TSCH_BOOL, TSCH_UINT, TSCH_SINT,
        TSCH_FLOAT, TSCH_UTF8, TSCH_BLOB, TSCH_COLLECTION, TSCH_VARIADIC
    };

    if( ok )
    {
        rows = (tsch_blob_t){
            .buf = row->schema->rows.buf + idx,
            .len = row->schema->rows.len - idx
        };
        tsch_iter_init( &iter, rows );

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

bool tsch_flater_init( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg )
{
    bool ok = (flat != NULL) && (schema != NULL) && (msg.buf != NULL) && (msg.len > 0);
    if( ok )
    {
        (void)tsch_iter_init( &flat->iter, msg );
        (void)tsch_flatrow_init( &flat->row, schema );
        flat->scope = 0;
        flat->idx = TSCH_NOTHING;
    }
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
    }
    return rv;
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
    tsch_flater_t *rv = flat;
    bool ok = (flat != NULL) && (initial != NULL) && (flat != initial);
    tsch_size_t item;
    if( ok ) { *flat = *initial; }
    while( (ok) && ((item = va_arg( argptr, tsch_size_t )) > 0) )
    {
        bool descend = (flat->idx > 0) && (flat->idx != TSCH_NOTHING) && (flat->row.sub > 0);
        tsch_flater_t child = { 0 };
        if( descend )
        {
            child = *flat;
            child.scope = flat->idx;
            child.idx = TSCH_NOTHING;
        }
        if( (descend) && (!tsch_flater_enter_scope( &child, flat )) )
        {
            flat->idx = 0;
            break;
        }
        if( descend ) { *flat = child; }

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

static bool tsch_flater_go_to_end( tsch_flater_t *flater )
{
    tsch_iter_t it = flater->iter;
    while( tsch_iter_next( &it ) ) { }
    bool ok = (tsch_iter_is_ok( &it )) && (tsch_iter_is_end( &it ));
    if( ok )
    {
        flater->iter = it;
        flater->idx = TSCH_NOTHING;
        ok = tsch_flatrow_decode( &flater->row, flater->scope );
    }
    return ok;
}

#if !TSCH_FLATER_PERMISSIVE
static bool tsch_iter_tag_is_first_in_scope( tsch_iter_t *item )
{
    tsch_iter_t scan = TSCH_ITER_INIT( item->blob );
    bool ok = false;

    while( !ok && tsch_iter_next( &scan ) )
    {
        if( scan.idx == item->idx ) { ok = true; }
        else if( (scan.idx > item->idx) || (scan.tag == item->tag) ) { break; }
    }
    return ok;
}

static bool tsch_iter_collection_is_unique( tsch_iter_t *scope )
{
    tsch_iter_t item = TSCH_ITER_INIT( scope->blob );
    bool ok = true;

    while( ok && tsch_iter_next( &item ) )
    {
        ok = tsch_iter_tag_is_first_in_scope( &item );
    }
    if( ok ) { ok = (tsch_iter_is_ok( &item )) && (tsch_iter_is_end( &item )); }
    return ok;
}

static bool tsch_flater_collection_item_is_valid( tsch_flater_t *flat )
{
    bool ok = true;
    if( flat->scope != 0 )
    {
        tsch_flatrow_t scope;
        ok = (tsch_flatrow_init( &scope, flat->row.schema )) && (tsch_flatrow_decode( &scope, flat->scope ));
        if( ok && (scope.ntype != TSCH_VARIADIC) ) { ok = (scope.ntype == TSCH_COLLECTION); }
    }
    if( ok ) { ok = tsch_iter_tag_is_first_in_scope( &flat->iter ); }
    return ok;
}
#endif

tsch_flater_t* tsch_flater_next( tsch_flater_t *flat )
{
    tsch_flater_t *rv = flat;
    bool ok = (flat != NULL);
    if( ok && (flat->iter.blob.buf == NULL) )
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
        else {}
    }
    // now if we iterate with binary message too, the approach is different
    else if( ok )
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
    return rv;
}

tsch_flater_t* tsch_flater_go_eof( tsch_flater_t *flat )
{
    tsch_flater_t *rv = flat;
    bool ok = (flat != NULL);
    if( ok ) { (void)tsch_flater_reset( flat ); }
    if( ok && (flat->iter.blob.buf != NULL) )
    {
        while( tsch_iter_next( &flat->iter ) ) { }
        if( !tsch_iter_is_end( &flat->iter ) )
        {
            tsch_flater_reset( flat );
        }
    }
    return rv;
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
    return (typ == TSCH_BOOL) || (typ == TSCH_UINT) || (typ == TSCH_SINT) || (typ == TSCH_FLOAT);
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
    if( tolen == sizeof(float) )
    {
        float output = (float)value;
        ok = ((double)output == value);
        if( ok ) { memcpy( to, &output, sizeof(output) ); }
    }
    else if( tolen == sizeof(double) )
    {
        memcpy( to, &value, sizeof(value) );
        ok = true;
    }
    else { }
    return ok;
}

static bool valconv_uint_fits_float( uint64_t value, uint8_t precision, uint16_t max_exponent )
{
    uint8_t bits = 0;
    for( uint64_t scan = value; scan != 0; scan >>= 1 ) bits++;
    bool ok = (bits == 0) || (bits <= max_exponent && bits <= precision);
    if( (!ok) && (bits <= max_exponent) )
    {
        uint8_t discarded = bits - precision;
        ok = (value & ((UINT64_C(1) << discarded) - 1)) == 0;
    }
    return ok;
}

static bool valconv_store_uint_float( uint8_t *to, tsch_size_t tolen, uint64_t value )
{
    bool ok = false;
    if( tolen == sizeof(float) )
    {
        ok = valconv_uint_fits_float( value, FLT_MANT_DIG, FLT_MAX_EXP );
        if( ok )
        {
            float output = (float)value;
            memcpy( to, &output, sizeof(output) );
        }
    }
    else if( tolen == sizeof(double) )
    {
        ok = valconv_uint_fits_float( value, DBL_MANT_DIG, DBL_MAX_EXP );
        if( ok )
        {
            double output = (double)value;
            memcpy( to, &output, sizeof(output) );
        }
    }
    else { }
    return ok;
}

static bool valconv_store_sint_float( uint8_t *to, tsch_size_t tolen, int64_t value )
{
    uint64_t magnitude = value < 0 ? UINT64_C(0) - (uint64_t)value : (uint64_t)value;
    bool ok = false;
    if( tolen == sizeof(float) )
    {
        ok = valconv_uint_fits_float( magnitude, FLT_MANT_DIG, FLT_MAX_EXP );
        if( ok )
        {
            float output = (float)value;
            memcpy( to, &output, sizeof(output) );
        }
    }
    else if( tolen == sizeof(double) )
    {
        ok = valconv_uint_fits_float( magnitude, DBL_MANT_DIG, DBL_MAX_EXP );
        if( ok )
        {
            double output = (double)value;
            memcpy( to, &output, sizeof(output) );
        }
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
        else if( totyp == TSCH_UINT ) { converted = valconv_store_uint( result, tolen, value ? 1 : 0 ); }
        else if( totyp == TSCH_SINT ) { converted = valconv_store_sint( result, tolen, value ? 1 : 0 ); }
        else if( totyp == TSCH_FLOAT ) { converted = valconv_store_uint_float( result, tolen, value ? 1 : 0 ); }
        else { }
    }
    else if( ok && (fromtyp == TSCH_UINT) )
    {
        uint64_t value;
        ok = valconv_load_uint( &value, from, fromlen );
        if( !ok ) { }
        else if( totyp == TSCH_BOOL )
        {
            ok = (value <= 1);
            bool output = value != 0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( totyp == TSCH_UINT ) { converted = valconv_store_uint( result, tolen, value ); }
        else if( totyp == TSCH_SINT )
        {
            ok = (value <= INT64_MAX);
            converted = valconv_store_sint( result, tolen, (int64_t)value );
        }
        else if( totyp == TSCH_FLOAT ) { converted = valconv_store_uint_float( result, tolen, value ); }
        else { }
    }
    else if( ok && (fromtyp == TSCH_SINT) )
    {
        int64_t value;
        ok = valconv_load_sint( &value, from, fromlen );
        if( ok && (totyp == TSCH_BOOL) )
        {
            ok = (value >= 0) && (value <= 1);
            bool output = value != 0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( ok && (totyp == TSCH_UINT) )
        {
            ok = (value >= 0);
            converted = valconv_store_uint( result, tolen, (uint64_t)value );
        }
        else if( totyp == TSCH_SINT ) { converted = valconv_store_sint( result, tolen, value ); }
        else if( totyp == TSCH_FLOAT ) { converted = valconv_store_sint_float( result, tolen, value ); }
        else { }
    }
    else if( ok && (fromtyp == TSCH_FLOAT) )
    {
        if( totyp == TSCH_FLOAT && tolen == fromlen )
        {
            memcpy( result, from, tolen );
            converted = true;
        }
        double value;
        if( !converted ) { ok = valconv_load_float( &value, from, fromlen ); }
        if( ok && !converted && (totyp == TSCH_BOOL) )
        {
            ok = (value == 0.0) || (value == 1.0);
            bool output = value != 0.0;
            memcpy( result, &output, sizeof(output) );
            converted = true;
        }
        else if( ok && !converted && (totyp == TSCH_UINT) )
        {
            ok = (value >= 0.0) && (value < 0x1p64);
            uint64_t output = (uint64_t)value;
            if( ok ) { ok = ((double)output == value); }
            converted = valconv_store_uint( result, tolen, output );
        }
        else if( ok && !converted && (totyp == TSCH_SINT) )
        {
            ok = (value >= -0x1p63) && (value < 0x1p63);
            int64_t output = (int64_t)value;
            if( ok ) { ok = ((double)output == value); }
            converted = valconv_store_sint( result, tolen, output );
        }
        else if( ok && !converted && (totyp == TSCH_FLOAT) ) { converted = valconv_store_float( result, tolen, value ); }
        else { }
    }
    else { }

    ok = ok && converted;
    if( ok ) { memcpy( to, result, tolen ); }
    return ok;
}

static tsch_size_t v_tsch_flater_read_any( tsch_flater_t *flat, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len, va_list argptr )
{
    tsch_size_t rv = 0;
    bool ok = (flat != NULL);
    // go to position if indexes are provided
    tsch_flater_t fl;
    if( ok ) { ok = (v_tausch_flater_go_to( &fl, flat, argptr ) != NULL); }

    if( ok ) { ok = (fl.idx != 0); }   // finding the item has failed, nothing to read

    // now we are in position for reading
    if( ok && (((fl.row.ntype == TSCH_BLOB) || (fl.row.ntype == TSCH_UTF8)) && (typ == TSCH_BLOB)) )
    {
        // using BLOB read method
        tsch_blob_t tmp = { .buf = buf, .len = len };
        rv = tsch_iter_read_blob( &fl.iter, &tmp );
    }
    else if( ok && (fl.row.ntype == TSCH_UINT) )
    {
        uint64_t res = 0;
        if( !tsch_iter_read_uint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) { rv = 0; }
        else if( valconv( typ, buf, len, TSCH_UINT, (uint8_t*)&res, sizeof(res) ) )
        {
            rv = len;
        }
        else { }
    }
    else if( ok && (fl.row.ntype == TSCH_SINT) )
    {
        int64_t res = 0;
        if( !tsch_iter_read_sint( &fl.iter, (uint8_t*)&res, sizeof(res) ) ) { rv = 0; }
        else if( valconv( typ, buf, len, TSCH_SINT, (uint8_t*)&res, sizeof(res) ) )
        {
            rv = len;
        }
        else { }
    }
    else if( ok && (fl.row.ntype == TSCH_FLOAT) )
    {
        tsch_size_t vlen = tsch_iter_vlen( &fl.iter );
        uint64_t res = 0;
        if( (vlen > sizeof(res)) || (!tsch_iter_read_typX( &fl.iter, (uint8_t*)&res, vlen )) ) { rv = 0; }
        else if( valconv( typ, buf, len, TSCH_FLOAT, (uint8_t*)&res, vlen ) )
        {
            rv = len;
        }
        else { }
    }
    else if( ok && (fl.row.ntype == TSCH_BOOL) )
    {
        // read out TSCH_BOOL-s, make type conversion if needed
        uint64_t res = 0;
        if( !tsch_iter_read_bool( &fl.iter, (bool*)&res ) ) { rv = 0; }
        else if( valconv( typ, buf, len, fl.row.ntype, (uint8_t*)&res, sizeof(bool) ) )
        {
            rv = len;
        }
        else { }
    }
    else if( ok && (fl.row.ntype == TSCH_FLAG) && (fl.iter.lc == 0) )
    {
        bool res = true;
        if( valconv( typ, buf, len, TSCH_BOOL, (uint8_t*)&res, sizeof(res) ) ) { rv = len; }
        else { }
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
    tsch_size_t rv = 0;
    bool ok = (flat != NULL) && (flat->idx != 0) && (flat->iter.blob.buf != NULL);

    if( ok )
    {
        va_start( argptr, len );
        rv = v_tsch_flater_read_any( flat, typ, buf, len, argptr );
        va_end( argptr );
    }

    return rv;
}

tsch_size_t tsch_flater_read_blob( tsch_flater_t *flat, tsch_blob_t *blob, ... )
{
    va_list argptr;
    tsch_size_t rv = 0;
    bool ok = (flat != NULL) && (flat->idx != 0) && (flat->iter.blob.buf != NULL) && (blob != NULL);

    if( ok )
    {
        va_start( argptr, blob );
        rv = v_tsch_flater_read_any( flat, TSCH_BLOB, blob->buf, blob->len, argptr );
        va_end( argptr );
    }

    return rv;
}

tsch_size_t tsch_flater_write_any( tsch_flater_t *flat, tsch_size_t nam, tsch_ntype_t typ, uint8_t *buf,
    tsch_size_t len )
{
    tsch_size_t rv = 0;
    bool ok = (flat != NULL) && (flat->idx != 0) && (flat->iter.blob.buf != NULL);

    tsch_flater_t initial = { 0 };
    if( ok ) { initial = *flat; }
    if( ok ) { ok = (tsch_flater_go_to_end( &initial )) && (tsch_iter_is_end( &initial.iter )); }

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
            ok = (buf != NULL) && (valconv( TSCH_BOOL, (uint8_t*)&value, sizeof(value), typ, buf, len )) && (value);
            if( ok )
            {
                rv = tsch_iter_write_flag( &fl.iter, fl.row.item ) ? 1 : 0;
                ok = false;
            }
        }
        if( ok && (fl.row.ntype != TSCH_FLAG) ) { ok = ntype_is_numeric( fl.row.ntype ); }
        tsch_size_t tolen = fl.row.ntype == TSCH_BOOL ? sizeof(bool) :
            fl.row.ntype == TSCH_FLOAT && typ == TSCH_FLOAT ? len : sizeof(uint64_t);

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
                    rv = tsch_iter_write_bool( &fl.iter, fl.row.item, buf ? (bool*)result : (bool*)NULL ) ? 1 : 0;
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
            if( fl.row.ntype == TSCH_FLOAT )
            {
                rv = tsch_iter_write_typX( &fl.iter, fl.row.item, NULL, tolen );
            }
            ok = false; // writing a cleared non-float field is not supported
        }
        if( ok )
        {
            // go through conversion
            bool converted = false;
            if( (fl.row.ntype == TSCH_FLOAT) && (typ != TSCH_FLOAT) )
            {
                tolen = sizeof(float);
                converted = valconv( fl.row.ntype, result, tolen, typ, buf, len );
                if( !converted )
                {
                    tolen = sizeof(double);
                    converted = valconv( fl.row.ntype, result, tolen, typ, buf, len );
                }
            }
            else { converted = valconv( fl.row.ntype, result, tolen, typ, buf, len ); }
            ok = converted;
        }
        if( ok && (fl.row.ntype == TSCH_UINT) )
        {
            uint64_t value = 0;
            memcpy( &value, result, tolen );
            rv = tsch_iter_write_uint( &fl.iter, fl.row.item, value );
        }
        if( ok && (fl.row.ntype == TSCH_SINT) )
        {
            int64_t value = result[tolen - 1] & 0x80 ? -1 : 0;
            memcpy( &value, result, tolen );
            rv = tsch_iter_write_sint( &fl.iter, fl.row.item, value );
        }
        if( ok && (fl.row.ntype == TSCH_BOOL) )
        {
            bool value = result[0] != 0;
            rv = tsch_iter_write_bool( &fl.iter, fl.row.item, &value ) ? 1 : 0;
        }
        if( ok && (fl.row.ntype == TSCH_FLOAT) )
        {
            rv = tsch_iter_write_typX( &fl.iter, fl.row.item, result, tolen );
        }
    }
    else { }

    return rv;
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
    bool rv = (flat != NULL) && (writer != NULL) && (flat->iter.blob.buf != NULL);
    tsch_flater_t original = { 0 };
    tsch_flater_t fl_ini = { 0 };
    if( rv )
    {
        original = *flat;
        fl_ini = *flat;
    }
    if( rv ) { rv = tsch_flater_go_to_end( &fl_ini ) && tsch_iter_is_end( &fl_ini.iter ); }
    tsch_size_t append_idx = fl_ini.iter.idx;
    tsch_blob_t message = fl_ini.iter.blob;
    tsch_iter_t root_before = TSCH_ITER_INIT( message );
    if( rv ) { while( tsch_iter_next( &root_before ) ) { } }
    if( rv ) { rv = tsch_iter_is_end( &root_before ); }
    tsch_size_t root_end_before = root_before.idx;

    fl_ini.iter.blob.buf = NULL;
    tsch_flater_t scope_item = { 0 };
    if( rv ) { rv = (tsch_flater_go_to( &scope_item, &fl_ini, nam ) != NULL); }
    if( rv )
    {
        scope_item.iter.blob = message;
        rv = (scope_item.idx != 0) && (scope_item.row.sub != 0);
    }

    if( rv ) { rv = tsch_iter_write_scope( &scope_item.iter, scope_item.row.item ); }
    tsch_flater_t fl = { 0 };
    if( rv ) { rv = tsch_flater_enter_scope( &fl, &scope_item ); }
    if( rv ) { rv = writer( &fl ); }
    if( rv ) { rv = tsch_flater_go_to_end( &fl ) && tsch_iter_is_end( &fl.iter ); }
    tsch_iter_t parent_end = scope_item.iter;
    if( rv ) { rv = tsch_iter_write_end( &fl.iter, &parent_end ); }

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
    }
    else { *flat = scope_item; }
    return rv;
}
