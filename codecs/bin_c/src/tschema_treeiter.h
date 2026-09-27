/*
 * tschema_treeiter.h
 *
 *  All rights reserved.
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

#ifndef SRC_TSCHEMA_TREEITER_H_
#define SRC_TSCHEMA_TREEITER_H_

#include "tschema_iterator.h"

/**
 * Enumeration of the TLV primitives
 */
typedef enum
{
    TSCH_NONE = 0,
    TSCH_FLAG,
    TSCH_BOOL,
    TSCH_UINT8,
    TSCH_UINT16,
    TSCH_UINT32,
    TSCH_UINT64,
    TSCH_SINT8,
    TSCH_SINT16,
    TSCH_SINT32,
    TSCH_SINT64,
    TSCH_FLOAT32,
    TSCH_FLOAT64,
    TSCH_UTF8,
    TSCH_BLOB,
    TSCH_COLLECTION,
    TSCH_VARIADIC
} tsch_ntype_t;

/** Flat-tree type-field occurrence modifier; the base type occupies bits 0..4. */
#define TSCH_SCHEMA_TYPE_MASK 0x1Fu
#define TSCH_SCHEMA_TYPE_SEQUENCE 0x20u

typedef struct tsch_schema_s tsch_schema_t;
typedef struct tsch_flatrow_s tsch_flatrow_t;
typedef struct tsch_treeiter_s tsch_treeiter_t;

/**
 * Structure that describes how to read out the schema from the memory.
 *
 * The Schema is provided with following densely coded TLV:
 *
 * -------------------------------
 * names : BLOB = 1 # zero ending UTF-8 strings one after another
 *
 * descriptions : BLOB = 2 # zero ending UTF-8 strings one after another
 *
 * rows : BLOB = 3 # continuous array of VLUINT( indexes ) as FLATROW, FLATROW, ...
 *  #
 *  # When names and descriptions are given then the blob contains rows with:
 *  # FLATROW := VLUINT(item), VLUINT(name), VLUINT(type), VLUINT(sub), VLUINT(next), VLUINT(desc)
 *  # type bits 0..4 are the base tsch_ntype_t; bit 5 marks a simple sequence occurrence.
 *  #
 *  # When descriptions are not given, then the blob contains rows with:
 *  # FLATROW := VLUINT(item), VLUINT(name), VLUINT(type), VLUINT(sub), VLUINT(next)
 *  #
 *  # The name and desc are byte index into the blobs of names and descriptions.
 *  # When names are not given, then the name is as continuous enumerator of names 1,2,3,...
 *
 * compress : BLOB = 4 # initial compression table of string characters.
 *  #
 *  # When the compress element is included in the schema flat tree TLV message, all the strings
 *  # names and descriptions must contain compressed strings.
 * -------------------------------
 *
 */
struct tsch_schema_s
{
    /// pointer to the memory that does conation VLUINT array of numbers
    tsch_blob_t rows;

    /// pointer to the memory where name strings start
    tsch_blob_t names;

    /// pointer to the memory where description strings start
    tsch_blob_t descriptions;

// pointer to the memory where string compression table resides
//tsch_blob_t compress;
};

/**
 * Initiate the schema structure.
 *
 * @attention The tlv shall not be freed from memory as long the schema is used.
 *
 * @param schema : tsch_schema_t* - structure to be initiated.
 * @param tlv : tsch_blob_t - densely coded TLV of the schema data.
 * @return : bool - true on success false on failure.
 */
bool tsch_schema_init( tsch_schema_t *schema, tsch_blob_t tlv );

/**
 * Find the name index from the names array using binary searching algorithm of the strings.
 *
 * @param schema : tsch_schema_t* - the schema from which the name is looked for.
 * @param name_x : UTF-8* - the name of the item.
 * @return size_t - index of the name or 0 when not found.
 */
tsch_size_t tsch_schema_name_n( tsch_schema_t *schema, char *name_x );

/**
 * Copy a string starting from index name_n in the strings blob to memory field
 * pointed by name_x with name_len available bytes. The destination is always
 * zero-terminated when name_x is non-null and name_len is nonzero.
 *
 * The name_n shall point to the correct index, i.e. to the beginning of the string, but
 * if it is not then the remainder of the string will be copied and total remainder available
 * is placed in return value.
 *
 * The source string must be zero-terminated within the blob. An unterminated
 * source, invalid offset, or invalid argument is rejected without reading past
 * the blob boundary.
 *
 * @param strings : const tsch_blob_t* - pointer to the blob containing array of strings.
 * @param name_x : char* - pointer to memory where to store the name string.
 * @param name_len : size_t - amount of memory available for the name string.
 * @param name_n : size_t - the index in name.
 * @return size_t - number of bytes in the string (can be more than name_len) or 0 on failure.
 *
 * @see TSCH_SCHEMA_STR_NAME
 * @see TSCH_SCHEMA_STR_DESC
 */
tsch_size_t tsch_schema_str( const tsch_blob_t *strings, char *name_x, tsch_size_t name_len, tsch_size_t name_n );

/**
 * Copy a name string to memory array nam_x that does have name index nam_n fromt schema sch.
 *
 * @param sch : tsch_schema_t* - pointer to the schema.
 * @param nam_x : char[] - a memory defined as array.
 * @param nam_n : size_t - the index of the string in schema.
 *
 * @see TSCH_SCHEMA_STR_DESC
 * @see tsch_schema_str
 *
 * @code
 * do
 * {
 *      char name[40];
 *      size_t nlen = TSCH_SCHEMA_STR_NAME( &sc, name, idx );
 *      if( nlen == 0 )
 *      {
 *          // handle error of index not found
 *      }
 *      else if( nlen >= sizeof(name) )
 *      {
 *          // handle the case when the name is longer than we retrieved.
 *          // note last byte in name is 0.
 *      }
 *      else
 *      {
 *          // we retrieved all bytes of the name
 *      }
 * }
 * while( 0 );
 * @endcode
 */
#define TSCH_SCHEMA_STR_NAME( sch, nam_x, nam_n ) \
		tsch_schema_str( &((sch)->names), (nam_x), sizeof(nam_x), (nam_n) )

/**
 * Copy a description string to memory array dsc_x that has description index dsc_n in schema sch.
 *
 * @param sch : tsch_schema_t* - pointer to the schema.
 * @param dsc_x : char[] - a memory defined as array.
 * @param dsc_n : size_t - the index of the string in schema.
 *
 * @see TSCH_SCHEMA_STR_NAME
 * @see tsch_schema_str
 */
#define TSCH_SCHEMA_STR_DESC( sch, dsc_x, dsc_n ) \
        tsch_schema_str( &((sch)->descriptions), (dsc_x), sizeof(dsc_x), (dsc_n) )

/**
 * Structure of defining the flat-tree row
 */
struct tsch_flatrow_s
{
    /// Reference to the schema structure
    tsch_schema_t *schema;

    /// Binary coded item number, tag value in TLV
    tsch_size_t item;

    /// Index of the name of the item (for human / json) in tsch_schema_t::names
    tsch_size_t name;

    /// Index of the description of the item, help text in tsch_schema_t::descriptions
    tsch_size_t desc;

    /// primitive type number
    tsch_ntype_t ntype;

    /// This concrete item may occur repeatedly as a simple sequence.
    bool sequence;

    /// table index to first subitem
    tsch_size_t sub;

    /// table index to next item on same scope
    tsch_size_t next;
};

/**
 * Initiate the flatrow structure.
 *
 * @param row : tsch_flatrow_t* - structure to initiate.
 * @param schema : tsch_schema_t* - the schema structure the row belongs to.
 * @return bool - true on success false on failure.
 */
bool tsch_flatrow_init( tsch_flatrow_t *row, tsch_schema_t *schema );

/** Function that does decode the flatrow from the table.
 *
 * @param row : tsch_flatrow_t - structure to fill with the data.
 * @param idx : size_t - index into rows memory.
 * @return bool - true on success, flase on failure.
 */
bool tsch_flatrow_decode( tsch_flatrow_t *row, tsch_size_t idx );

/**
 * Iterator over one scope of the schema flat tree.
 *
 * The iterator contains no binary message state. The first index identifies
 * the first direct child of the current scope; next follows only flat-row next
 * links and therefore does not enter child scopes implicitly.
 */
struct tsch_treeiter_s
{
    /// Currently decoded row; valid only when idx identifies a row.
    tsch_flatrow_t row;

    /// Current row index, TSCH_NOTHING before the first row, or 0 at end.
    tsch_size_t idx;

    /// Index of the first direct child row in this scope, or 0 for an empty scope.
    tsch_size_t first;

    /// Type of the row that owns this scope; needed to distinguish COLLECTION and VARIADIC.
    tsch_ntype_t scope_type;
};

/**
 * Initialize a schema-only iterator before the first direct row of the root
 * flat-tree scope. No binary message iterator or flaterator is required.
 */
bool tsch_treeiter_init( tsch_treeiter_t *tree, tsch_schema_t *schema );

/** Reset a tree iterator to before the first direct child of its current scope. */
tsch_treeiter_t* tsch_treeiter_reset( tsch_treeiter_t *tree );

/** Advance to the next direct child row without entering nested scopes. */
bool tsch_treeiter_next( tsch_treeiter_t *tree );

/**
 * Initialize separate iterator storage before the first row of the COLLECTION
 * or VARIADIC selected by parent. Parent is left unchanged and scope must not
 * alias parent.
 */
bool tsch_treeiter_enter_scope( tsch_treeiter_t *scope, const tsch_treeiter_t *parent );

/** Find a name among the direct children of the current scope. Failure preserves position. */
bool tsch_treeiter_go_to_name( tsch_treeiter_t *tree, tsch_size_t name );

/** Find a tag among the direct children of the current scope. Failure preserves position. */
bool tsch_treeiter_go_to_tag( tsch_treeiter_t *tree, tsch_size_t tag );
#endif /* SRC_TSCHEMA_TREEITER_H_ */
