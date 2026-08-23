/*
 * tschema_check.h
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

#ifndef SRC_TAUSCHEMA_CHECK_H_
#define SRC_TAUSCHEMA_CHECK_H_

#include <stdarg.h>
#include "tschema_codec.h"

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

typedef struct tsch_schema_s tsch_schema_t;
typedef struct tsch_flatrow_s tsch_flatrow_t;
typedef struct tsch_flaterator_s tsch_flater_t;

typedef enum
{
    TSCH_FLATER_SCHEMA_CLAMP_MIN,
    TSCH_FLATER_SCHEMA_CLAMP_MAX,
    TSCH_FLATER_DESTINATION_CLAMP_MIN,
    TSCH_FLATER_DESTINATION_CLAMP_MAX,
    TSCH_FLATER_SOURCE_TYPE_WIDER,
    TSCH_FLATER_FLAG_FALSE_OMITTED,
    TSCH_FLATER_MALFORMED_ITEM,
    TSCH_FLATER_SCHEMA_UNKNOWN_ITEM,
    TSCH_FLATER_UNSAFE_WIRE_STRUCTURE,
    TSCH_FLATER_COLLECTION_TAG_CHECK
} tsch_flater_error_reason_t;

/**
 * Report a schema-aware codec condition. Return false to report without veto
 * and true to veto the affected item. The callback receives the scoped working
 * flaterator, so its current row, tag, name, schema type, iterator state, and
 * root diagnostic state are available for inspection.
 *
 * Clamp reasons and TSCH_FLATER_SOURCE_TYPE_WIDER append a tsch_ntype_t peer
 * type followed by the original value. The peer is the destination type while
 * reading and source type while writing. While reading, retrieve the original
 * value according to the current schema row type; while writing, use the peer
 * source type: uint64_t for unsigned, int64_t for signed, and double for
 * floating values. Other reasons append no arguments.
 *
 * A custom callback should normally delegate to one of the public *_error_vcb
 * policies before applying additional rules. Use va_copy when the callback
 * needs to inspect arguments after delegation.
 */
typedef bool (*tsch_flater_error_cb_t)( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... );

bool tsch_flater_permissive_error_vcb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, va_list args );
bool tsch_flater_strict_error_vcb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, va_list args );
bool tsch_flater_permissive_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... );
bool tsch_flater_strict_error_cb( tsch_flater_t *flat, tsch_flater_error_reason_t reason, ... );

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
 * @example
 *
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
 */
#define TSCH_SCHEMA_STR_NAME( sch, nam_x, nam_n ) \
		tsch_schema_str( &((sch)->names), (nam_x), sizeof(nam_x), (nam_n) )

/**
 * Copy a description string to memory array nam_x that does have name index nam_n fromt schema sch.
 *
 * @param sch : tsch_schema_t* - pointer to the schema.
 * @param nam_x : char[] - a memory defined as array.
 * @param nam_n : size_t - the index of the string in schema.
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
 * Iterator into the flat three
 */
struct tsch_flaterator_s
{
    tsch_flatrow_t row;

    tsch_size_t scope;

    tsch_size_t idx;

    tsch_iter_t iter;

    /// Callback-selected validation policy; never NULL after initialization.
    tsch_flater_error_cb_t error_cb;

    /// Stable root initialized to self; scoped and navigation copies retain it.
    tsch_flater_t *root;

    /// Sticky root diagnostic state. Access child state through child.root.
    bool has_errors;

    /// Largest tag observed in the current COLLECTION scope.
    tsch_size_t largest_tag;

};

/**
 * Initialise a flaterator that reads an existing message.
 *
 * @param flat : tsch_flater_t* - the flaterator.
 * @param schema : tsch_schema_t* - the schema for verifications and automation.
 * @param msg : tsch_blob_t - message storage and length.
 * @return bool - true on success false on failure.
 */
bool tsch_flater_init_input( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg, tsch_flater_error_cb_t error_cb );

/**
 * Initialise a flaterator for a new empty message. The returned flaterator is
 * positioned at its decoded TE and is immediately ready for writing.
 *
 * @param flat : tsch_flater_t* - the flaterator.
 * @param schema : tsch_schema_t* - the schema for verifications and automation.
 * @param msg : tsch_blob_t - writable message storage and capacity.
 * @return bool - true on success false on failure.
 */
bool tsch_flater_init_output( tsch_flater_t *flat, tsch_schema_t *schema, tsch_blob_t msg, tsch_flater_error_cb_t error_cb );

/**
 * Reset the flaterator to the beginning of its current scope.
 *
 * @param flat : tsch_flater_t* - pointer to the object to reset.
 * @return tsch_flater_t* - pointer to the same object as the argument.
 */
tsch_flater_t* tsch_flater_reset( tsch_flater_t *flat );

/** Clear only the sticky root diagnostic flag. */
tsch_flater_t* tsch_flater_reset_errors( tsch_flater_t *flat );

/**
 * Initialise a separate flaterator for the contents of the COLLECTION or
 * VARIADIC currently selected by parent. The child has its own binary iterator,
 * starts before the first item, and can be reset independently. The parent is
 * left unchanged on the scope item.
 *
 * @param scope : tsch_flater_t* - separate storage to initialise for the child scope.
 * @param parent : const tsch_flater_t* - flaterator positioned on a scope item.
 * @return bool - true when the child scope was entered, false on invalid input.
 */
bool tsch_flater_enter_scope( tsch_flater_t *scope, const tsch_flater_t *parent );

/**
 * Initialise flat from initial and find the requested name from its current
 * flat-tree scope. Additional names describe successive child scopes, which
 * are entered internally. Initial is left unchanged and flat must use separate
 * storage.
 *
 * The index arguments list is relation from current position. Termination 0 will be
 * added by the macro.
 *
 * @param flat : tsch_flater_t* - separate storage filled with the result.
 * @param initial : const tsch_flater_t* - initial position, left unchanged.
 * @param ... : size_t - 0 terminated list of indexes of tlv item's name field
 * @return tsch_flater_t* - pointer to the same object as the argument
 *
 * @example
 *
 * tsch_flater_t found;
 * (void)tsch_flater_go_to( &found, &fl,
 *      TSCH_NAM_DEVICE_INFO_info,
 *      TSCH_NAM_DEVICE_INFO_name,
 *      TSCH_NAM_DEVICE_INFO_orig );
 *
 */
#define tsch_flater_go_to( flat, initial, ... ) ({                                    \
    tsch_flater_t* tsch_flater_go_to_donotuse( tsch_flater_t*, const tsch_flater_t*, ... ); \
    tsch_flater_go_to_donotuse( (flat), (initial), ##__VA_ARGS__, 0 ); })

/**
 * Advance the iterator to the next schema-described message element. It stays
 * in the same scope and jumps over subscopes.
 *
 * Schema-unknown items are reported through error_cb and skipped. COLLECTION
 * duplicate policy is selected by error_cb; the permissive default accepts a
 * duplicate and the strict default reports and skips it. VARIADIC tags may
 * repeat under every policy.
 *
 * @param flat : tsch_flater_t* -the flaterator to advance.
 * @return bool - true when the flaterator advanced to a schema-described item;
 * false when no next item is available or advancing failed.
 */
bool tsch_flater_next( tsch_flater_t *flat );

/**
 * Get the current decoded flat tree row.
 *
 * @param flat : tsch_flater_t* -the flaterator.
 * @return tsch_flatrow_t*
 */
#define tsch_flater_get( flat ) (&(flat)->row)

/**
 * Get the tag of current item in string format. Will return NULL if there is
 * no string possible.
 *
 * @param flat : tsch_flater_t* - the flaterator object.
 * @return char* - pointer to the tag name string (utf-8).
 */
char* tsch_flater_tag_x( tsch_flater_t *flat );

/**
 * Get the tag of current item in string enumerator format.
 *
 * @param flat : tsch_flater_t* -the flaterator.
 * @return size_t - the enumerator of name.
 */
#define tsch_flater_tag_n( flat ) ((flat)->row.name)

/**
 * Check if the parameter matches with tag or name of current item in schema.
 *
 * @param flat : tsch_flater_t* -the flaterator.
 * @return bool - true if the item is currently pointed.
 */
#define tsch_flater_is_tag_n( flat, itm ) (tsch_flater_tag_n(flat) == (itm))

/**
 * Read the value based of current item. It does not change current flaterator
 * and does create a copy before it does advance to the id field.
 *
 * It does know if BLOB or UTF-8 is read and will call relevant methods.
 * Passing a value pointer type not listed by tsch_flater_read_select produces
 * a compile-time error.
 * Integer values are clamped to the intersection of schema and destination
 * ranges. The clamped destination is written even when policy veto makes the
 * call return false. FLOAT32/FLOAT64 conversions use the schema width for
 * writing and the wire width for reading.
 *
 * The terminating 0 will be attended by the macros to the flater_rd function call.
 *
 * @param flat : tsch_flater_t* - the flaterator to use basis for the reading.
 * @param typ : tsch_ntype_t - which primitive is pointed by the buffer.
 * @param buf : uint8_t* - pointer to the variable memory.
 * @param len : size_t - length of the buf in bytes.
 * @param ... : size_t - the 0 terminated list of indexes of tlv item's name field for location change before write.
 * @return bool - true on success, false on failure or policy veto.
 *
 */
#define tsch_flater_read( flat, value, ... ) ({                                                          \
    bool tsch_flater_read_any( tsch_flater_t *, tsch_ntype_t, uint8_t *, size_t, ... );                 \
    bool tsch_flater_read_blob( tsch_flater_t *, tsch_blob_t*, ... );                                  \
    bool tsch_flater_read_donotuse( void )                                                             \
        __attribute__((error("tsch_flater_read does not support this value type")));                  \
    bool rv = tsch_flater_read_select( (flat), (value), ##__VA_ARGS__ ); rv; })

/**
 * Convenient macro for reading value from message into any kind of data containers.
 *
 * @param flat : tsch_flater_t* - pointer to the flaterotator
 * @param value : various* - pointer to the various data containers
 * @param ... : size_t - indexes of the names, does not need to be 0 ending
 * For tsch_blob_t, len is the destination capacity on entry and the decoded
 * value length on success. It is unchanged on failure.
 *
 * @return bool - true on success, false on failure or policy veto.
 *
 * @example
 * do{
 *      uint32_t retv;
 *      if( tsch_flater_read( &fl, &retv,
 */
#define tsch_flater_read_select( flat, value, ... ) _Generic((value),                                                     \
 bool*          : tsch_flater_read_any((flat), TSCH_BOOL,  (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 uint8_t*       : tsch_flater_read_any((flat), TSCH_UINT8,  (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 uint16_t*      : tsch_flater_read_any((flat), TSCH_UINT16, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 uint32_t*      : tsch_flater_read_any((flat), TSCH_UINT32, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 uint64_t*      : tsch_flater_read_any((flat), TSCH_UINT64, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 int8_t*        : tsch_flater_read_any((flat), TSCH_SINT8,  (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 int16_t*       : tsch_flater_read_any((flat), TSCH_SINT16, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 int32_t*       : tsch_flater_read_any((flat), TSCH_SINT32, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 int64_t*       : tsch_flater_read_any((flat), TSCH_SINT64, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 float*         : tsch_flater_read_any((flat), TSCH_FLOAT32, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 double*        : tsch_flater_read_any((flat), TSCH_FLOAT64, (uint8_t*)(value), sizeof((value)[0]), ##__VA_ARGS__,0), \
 tsch_blob_t*   : tsch_flater_read_blob((flat), (tsch_blob_t*)(value), ##__VA_ARGS__,0),                    \
 default        : tsch_flater_read_donotuse()                                                               \
)

/**
 * Append a schema-described value to the current message scope. The supplied
 * flaterator must point at that scope's current TE. On success it advances to
 * the new TE and remains ready for another write. A reset flaterator is rejected
 * until reading has advanced it to the end of its scope.
 *
 * It does know if BLOB or UTF-8 is written and will call relevant methods.
 * Passing a value pointer type not listed by tsch_flater_write_select produces
 * a compile-time error.
 * Numeric values are clamped to the schema range. Policy acceptance writes the
 * clamped value; veto rolls the item back. FLOAT32 writes four bytes and
 * FLOAT64 writes eight bytes.
 *
 * The name is resolved in the current schema scope. If the name is not found or the
 * flaterator is not at the current end, writing fails and the flaterator is unchanged.
 *
 * @param flat : tsch_flater_t* - the flaterator to use basis for the writing.
 * @param name : size_t - index of tlv item's name field for location change before write.
 * @param value : mixed* - pointer to the variable memory.
 * @return bool - true on success, false on failure.
 */
#define tsch_flater_write( flat, name, value ) ({                                                               \
  bool tsch_flater_write_any( tsch_flater_t*, tsch_size_t, tsch_ntype_t, uint8_t*, tsch_size_t );          \
  bool tsch_flater_write_blob( tsch_flater_t*, tsch_size_t, tsch_blob_t* );                                \
  bool tsch_flater_write_str( tsch_flater_t*, tsch_size_t, char* );                                       \
  bool tsch_flater_write_donotuse( void )                                                                 \
      __attribute__((error("tsch_flater_write does not support this value type")));                        \
  bool rv = tsch_flater_write_select( (flat), (name), (value) ); rv; })

#define tsch_flater_write_select( flat, nam, value ) _Generic((value),                                         \
 bool*          : tsch_flater_write_any((flat), (nam), TSCH_BOOL,     (uint8_t*)(value), sizeof((value)[0]) ), \
 uint8_t*       : tsch_flater_write_any((flat), (nam), TSCH_UINT8,    (uint8_t*)(value), sizeof((value)[0]) ), \
 uint16_t*      : tsch_flater_write_any((flat), (nam), TSCH_UINT16,   (uint8_t*)(value), sizeof((value)[0]) ), \
 uint32_t*      : tsch_flater_write_any((flat), (nam), TSCH_UINT32,   (uint8_t*)(value), sizeof((value)[0]) ), \
 uint64_t*      : tsch_flater_write_any((flat), (nam), TSCH_UINT64,   (uint8_t*)(value), sizeof((value)[0]) ), \
 int8_t*        : tsch_flater_write_any((flat), (nam), TSCH_SINT8,    (uint8_t*)(value), sizeof((value)[0]) ), \
 int16_t*       : tsch_flater_write_any((flat), (nam), TSCH_SINT16,   (uint8_t*)(value), sizeof((value)[0]) ), \
 int32_t*       : tsch_flater_write_any((flat), (nam), TSCH_SINT32,   (uint8_t*)(value), sizeof((value)[0]) ), \
 int64_t*       : tsch_flater_write_any((flat), (nam), TSCH_SINT64,   (uint8_t*)(value), sizeof((value)[0]) ), \
 float*         : tsch_flater_write_any((flat), (nam), TSCH_FLOAT32,  (uint8_t*)(value), sizeof((value)[0]) ), \
 double*        : tsch_flater_write_any((flat), (nam), TSCH_FLOAT64,  (uint8_t*)(value), sizeof((value)[0]) ), \
 tsch_blob_t* : tsch_flater_write_blob((flat), (nam), (tsch_blob_t*)(value) ),  \
 char*          : tsch_flater_write_str((flat), (nam), (char*)(value) ), \
 default        : tsch_flater_write_donotuse()                            \
)


/**
 * Callback function type for writing scope contents. The scope is already opened and when the function
 * returns true, the scope will be closed.
 *
 * @param flat : tsch_flater_t* - the flaterator that is aligned to the beginning of the scope.
 * @return bool - true if all writing went well, false when the writing of scope shall be rolled back.
 */
typedef bool (*tsch_flater_scope_writer_f)( tsch_flater_t *flat );

/**
 * Write the scope (COLLECTION or VARIADIC) that has name index nam according to flat tree.
 * Writing of the scope body is handled by the writer callback function. Once the writer does return true
 * scope will be closed; otherwise the output is rolled back to its previous end.
 *
 * The supplied flaterator must point at the current TE of its scope. It remains the
 * stable parent while the callback receives an independent, empty child scope
 * positioned for immediate writing. On success the supplied flaterator advances to
 * the new parent-scope TE and remains ready for another write. A reset flaterator is
 * rejected, and failure preserves its state.
 * COLLECTION duplicate checking is intentionally deferred; duplicate lookup results
 * are undefined. VARIADIC scopes permit repeated tags.
 *
 * @param flat : tsch_flater_t* - the flaterator into position where to write.
 * @param nam : size_t - the name of the item in flat tree.
 * @param writer : tsch_flater_scope_writer_f - callback that shall write the body into the message.
 * @return bool - true when the scope writing was successful.
 *
 * @example with standard gnu11
 *
 * do
 * {
 *      rv = rv && tsch_flater_write_scope( &fl, TSCH_NAM_DEVICE_INFO_name, ({ bool _fn_( tsch_flater_t *sfl )
 *      {
 *          bool srv = true;
 *          uint32_t origin = get_my_missing_origin();
 *          srv = srv && ( tsch_flater_write_any( sfl, &origin, sizeof(origin), TSCH_NAM_DEVICE_INFO_orig ) > 0 );
 *          srv = srv && ( tsch_flater_write_any( sfl, NULL, 20, TSCH_NAM_DEVICE_INFO_data ) > 0 );
 *          return srv;
 *      };_fn_;}));
 * }
 * while(0);
 *
 * // or following style
 *
 * do
 * {
 *      bool nestfn_look_for_name( tsch_flater_t *sfl )
 *      {
 *          bool srv = true;
 *          uint32_t origin = get_my_missing_origin();
 *          srv = srv && ( tsch_flater_write_any( sfl, &origin, sizeof(origin), TSCH_NAM_DEVICE_INFO_orig ) > 0 );
 *          srv = srv && ( tsch_flater_write_any( sfl, NULL, 20, TSCH_NAM_DEVICE_INFO_data ) > 0 );
 *          return srv;
 *      }
 *      rv = rv && tsch_flater_write_scope( &fl, TSCH_NAM_DEVICE_INFO_name, nestfn_look_for_name );
 * }
 * while(0);
 *
 * // or following style
 *
 * do
 * {
 *      auto bool nestfn_look_for_name( tsch_flater_t *sfl );
 *      rv = rv && tsch_flater_write_scope( &fl, TSCH_NAM_DEVICE_INFO_name, nestfn_look_for_name );
 *      bool nestfn_look_for_name( tsch_flater_t *sfl )
 *      {
 *          bool srv = true;
 *          uint32_t origin = get_my_missing_origin();
 *          srv = srv && ( tsch_flater_write_any( sfl, &origin, sizeof(origin), TSCH_NAM_DEVICE_INFO_orig ) > 0 );
 *          srv = srv && ( tsch_flater_write_any( sfl, NULL, 20, TSCH_NAM_DEVICE_INFO_data ) > 0 );
 *          return srv;
 *      }
 * }
 * while(0);
 *
 *
 */
bool tsch_flater_write_scope( tsch_flater_t *flat, tsch_size_t nam, tsch_flater_scope_writer_f writer );

/*
 * Helper macros for combining indexes
 */
#ifndef COMB
#define COM1(X, Y) X##Y // helper macro
#define COMB(X, Y) COM1(X, Y)
#endif

/**
 * Macro sugar that helps to write the code more understandable of what it does. Requires gnu11 standard.
 *
 * @example
 *
 * rv = rv & TSCH_FLATER_WRITE_SCOPE( &fl, TSCH_NAM_DEVICE_INFO_name )
 * {
 *      // this is nested function scope that is placed as argument for write_scope
 *      bool srv = true;
 *      uint32_t origin = get_my_missing_origin();
 *      srv = srv && ( tsch_flater_write_any( sfl, &origin, sizeof(origin), TSCH_NAM_DEVICE_INFO_orig ) > 0 );
 *      srv = srv && ( tsch_flater_write_any( sfl, NULL, 20, TSCH_NAM_DEVICE_INFO_data ) > 0 );
 *      return srv;
 * }
 * TSCH_FLATER_CLOSE_SCOPE;
 *
 */
#define TSCH_FLATER_WRITE_SCOPE( fl, nam )                                                \
    ({                                                                                      \
    auto bool COMB( nestfn, __LINE__ )( tsch_flater_t* );                                 \
    bool rv = tsch_flater_write_scope( (fl), (nam), COMB( nestfn, __LINE__ ) );           \
    bool COMB( nestfn, __LINE__ )( tsch_flater_t* sfl )

#define TSCH_FLATER_CLOSE_SCOPE rv;});

#endif /* SRC_TAUSCHEMA_CHECK_H_ */
