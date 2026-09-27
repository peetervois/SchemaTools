/*
 * TauSchema Tree Iterator C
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

#include "tschema_treeiter.h"
#include "string.h"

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
    row->sequence = false;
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
        ok = ((encoded_type & ~(tsch_size_t)(TSCH_SCHEMA_TYPE_MASK | TSCH_SCHEMA_TYPE_SEQUENCE)) == 0) &&
             ((encoded_type & TSCH_SCHEMA_TYPE_MASK) < (sizeof(schema_types) / sizeof(schema_types[0])));
    }
    if( ok )
    {
        row->ntype = schema_types[encoded_type & TSCH_SCHEMA_TYPE_MASK];
        row->sequence = (encoded_type & TSCH_SCHEMA_TYPE_SEQUENCE) != 0;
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

bool tsch_treeiter_init( tsch_treeiter_t *tree, tsch_schema_t *schema )
{
    bool ok = (tree != NULL) && (schema != NULL);
    tsch_treeiter_t initial = { 0 };
    if( ok ) { ok = tsch_flatrow_init( &initial.row, schema ); }
    if( ok ) { ok = tsch_flatrow_decode( &initial.row, 0 ); }
    if( ok )
    {
        initial.idx = TSCH_NOTHING;
        initial.first = initial.row.sub;
        initial.scope_type = initial.row.ntype;
        *tree = initial;
    }
    return ok;
}

tsch_treeiter_t* tsch_treeiter_reset( tsch_treeiter_t *tree )
{
    if( tree != NULL ) { tree->idx = TSCH_NOTHING; }
    return tree;
}

bool tsch_treeiter_next( tsch_treeiter_t *tree )
{
    bool ok = (tree != NULL) && (tree->row.schema != NULL);
    tsch_size_t next = 0;
    tsch_flatrow_t row = { 0 };
    if( (ok) && (tree->idx == TSCH_NOTHING) ) { next = tree->first; }
    else if( (ok) && (tree->idx > 0) ) { next = tree->row.next; }
    else { ok = false; }
    if( (ok) && (next > 0) && (next != TSCH_NOTHING) )
    {
        row = tree->row;
        ok = tsch_flatrow_decode( &row, next );
    }
    else { ok = false; }
    if( ok )
    {
        tree->row = row;
        tree->idx = next;
    }
    else if( tree != NULL ) { tree->idx = 0; }
    else { }
    return ok;
}

bool tsch_treeiter_enter_scope( tsch_treeiter_t *scope, const tsch_treeiter_t *parent )
{
    bool ok = (scope != NULL) && (parent != NULL) && (scope != parent) && (parent->row.schema != NULL) && (parent->idx > 0) && (parent->idx != TSCH_NOTHING) &&
              ((parent->row.ntype == TSCH_COLLECTION) || (parent->row.ntype == TSCH_VARIADIC));
    tsch_treeiter_t child = { 0 };
    if( ok ) { ok = tsch_flatrow_init( &child.row, parent->row.schema ); }
    if( ok )
    {
        child.idx = TSCH_NOTHING;
        child.first = parent->row.sub;
        child.scope_type = parent->row.ntype;
        *scope = child;
    }
    return ok;
}

static bool tsch_treeiter_go_to( tsch_treeiter_t *tree, tsch_size_t value, bool by_name )
{
    bool found = false;
    bool ok = (tree != NULL) && (tree->row.schema != NULL);
    tsch_treeiter_t candidate = { 0 };
    if( ok )
    {
        candidate = *tree;
        (void)tsch_treeiter_reset( &candidate );
    }
    while( (ok) && (!found) && tsch_treeiter_next( &candidate ) )
    {
        found = by_name ? (candidate.row.name == value) : (candidate.row.item == value);
    }
    if( found ) { *tree = candidate; }
    return found;
}

bool tsch_treeiter_go_to_name( tsch_treeiter_t *tree, tsch_size_t name )
{
    return tsch_treeiter_go_to( tree, name, true );
}

bool tsch_treeiter_go_to_tag( tsch_treeiter_t *tree, tsch_size_t tag )
{
    return tsch_treeiter_go_to( tree, tag, false );
}
