# README of SchemaTools

Schema tools has been created to help on software communication interface 
description, interface consistency verification, message correctness verification
and automatic conversion between different formats: binary TLV, json and other 
language specific dictionaries.

Several tools exist like Protocol Buffers and others. Those systems
have some limitations or have grown over time to be over-complex that led to 
creation of this software. Thus this does have strong influence on those 
developments, I have tried to simplify the schema language to keep it very 
flexible, small and functional. The aim is to keep it small and simple.

## Contents

- [How to use](#how-to-use)
	- [Checking the schema file consistency](#checking-the-schema-file-consistency)
	- [Validating the Python dict](#validating-the-python-dict)
	- [Verifying a composed simple-TLV message](#verifying-a-composed-simple-tlv-message)
	- [API](#api)
- [Sample Schema file](#sample-schema-file)
- [Schema Description](#schema-description)
	- [Basic principles](#basic-principles) &lt;scope.name&gt; : &lt;scope.type&gt; = &lt;instance&gt; # &lt;comment&gt;
	- [Primitive Types](#primitive-types) FLAG ; BOOL ; UINT8..64 ; SINT8..64 ; FLOAT32,64 ; UTF8 ; BLOB
	- [Complex Types](#complex-types)
		- [VARIADIC](#variadic)
		- [COLLECTION](#collection)
		- [Simple sequences](#simple-sequences)
		- [Choosing a simple sequence or VARIADIC](#choosing-a-simple-sequence-or-variadic)
- [Tricks and Tips](#tricks-and-tips)
	- [ENUMERATIONS](#enumerations)
	- [Subset of Schema](#subset-of-schema)
- [License](#license)
 
## How to use

### Checking the schema file consistency
 
 The checker is Python3 script, you can run it, the help shows:
 
 ``` shell
 $ ./schemacheck.py -h
usage: schemacheck.py [-h] [--php] 
                      [--json {full,no-desc,off}]
                      [--C {full,no-desc,no-name,off}]
                      [--out-path OUT_PATH] fname

Validate and process Tauria's schema files.

positional arguments:
  fname       The file name to start the schema parsing from.

options:
  -h, --help            show this help message and exit
  --php                 produce a PHP flat tree
  --json {full,no-desc,off}
                        produce a JSON flat tree; optionally omit descriptions
  --C {full,no-desc,no-name,off}
                        produce a C flat tree; optionally omit descriptions or names
  --out-path OUT_PATH   directory in which generated files are written
```

The `--json` output is named `tschema_<schema-name>_schema.json` and uses the same
flat-tree row fields as generated PHP schemas. It is intended for language-neutral
codecs such as the JavaScript codec. Use `--json full` for descriptions or
`--json no-desc` to omit them; the default `--json off` produces no JSON output.
 
 Currently the **schemacheck.py** does parse the file and build schema tree into memory. 
 At the same time it does check the consistency of the schema against the basic principles of the schema.
 
### Validating the Python dict

The method **SchemaFactory.pydict()** does verify the contents of the dictionary and remove the items
that do not match with the schema. It may raise exception when error is found, it can only print into stdout 
the error messages. It may remove the items silently. Return values will also inform the caller what happened:

**-1** Some items have been removed from the dict structure, it is ok to use it though. When the application
has been composing the dictionary, then it may be good idea to raise exception too, since it points to bug.

**0** The so called dict to verify is not trustworthy at all. Do not proceed with using it.

**1** The verification passed without changes into the dictionary.


```Python
from schemacheck import SchemaFactory

themessage = {}

factory = SchemaFactory()
factory.loadfile( "nice.schema" )
factory.pydict( themessage )

```

### Verifying a composed simple-TLV message

The following checks apply to the lean `simple_tlv` codec and require the flat-tree
schema generated from the same schema version as the message. They distinguish wire
validity (complete, well-formed TLV items and scopes) from schema-aware acceptance.
An empty, valid root message decodes to an empty list, so test explicitly for the
documented failure value rather than using the result as a boolean.

<details>
<summary>Python 3 — schema-aware acceptance</summary>

`codecs/bin_py3/src/codec.py` validates the complete message while decoding it. A
`None` result means that the binary is malformed or that a known schema item has an
incompatible form or value. Any list, including `[]`, is an accepted message.

```python
from src.codec import decode

decoded = decode(schema, message)
is_valid = decoded is not None
```

Unknown, well-formed items are skipped with a warning, and the first repeated item in
a `COLLECTION` is retained. This is permissive schema matching, not a rejection of
every item absent from the schema.

</details>

<details>
<summary>JavaScript — schema-aware acceptance</summary>

`TschCodec.decode()` performs the equivalent check. It returns `null` for malformed
binary data or an incompatible known schema item; an empty array is valid.

```js
const decoded = TschCodec.decode(schema, message);
const isValid = decoded !== null;
```

As in Python, unknown well-formed items are skipped and the first duplicate
`COLLECTION` member is retained. Therefore this check is permissive with respect to
unknown items and collection duplicates.

</details>

<details>
<summary>C — complete wire validation, with optional strict schema matching</summary>

The raw iterator verifies the complete TLV structure, including every nested scope.
Messages produced by the C writer contain a root TE, which this check requires.

```c
tsch_iter_t iter;
bool is_valid;

tsch_iter_init_input(&iter, message);
while (tsch_iter_next(&iter)) { }
is_valid = tsch_iter_is_ok(&iter) && tsch_iter_is_end(&iter);
```

For schema matching, initialize the flaterator with
`tsch_flater_strict_error_cb` and traverse every scope with `tsch_flater_next()` and
`tsch_flater_enter_scope()`. Unknown items are reported and skipped, duplicate
`COLLECTION` tags are reported and skipped, and `VARIADIC` duplicates remain valid.
Inspect the root flaterator's sticky `has_errors` after traversal. The C library does
not yet expose one function that performs
a complete recursive schema-and-value validation: the application must also read each
known primitive with `tsch_flater_read()` using its expected destination type.

</details>

<details>
<summary>PHP — complete wire validation</summary>

The raw `Iterator` checks the complete TLV structure, including nested scopes. A
message composed by the PHP encoder has a root TE, which the check requires.

```php
use Tauria\Schematools\Iterator;

$iter = new Iterator($message);
while ($iter->next()) { }
$isValid = $iter->is_ok() && $iter->is_end();
```

`decode_message()` is useful for conversion to PHP data, but it is not currently a
strict schema validator: unknown schema tags end its flaterator walk rather than
producing a validation result. PHP therefore currently provides wire validation only;
strict schema-and-value validation still needs a library implementation.

</details>

### API

[`TLV API`](codecs/README.md) describes the lean binary TLV message coding.

[`C API`](codecs/bin_c/README.md) describes how to use the library using
the C language. Two modes are available:
- smaller and faster does handle the TLV reading and writing without schema awareness.
- additional application layer that does verify the binary TLV against the schema
	in every step. A user overloadable callback function is used to track every issue 
	identified.
 
 [`JS API`](codecs/bin_js/README.md) describes how to perform conversion
 between the binary TLV and JSON object.
 
 [`Python3 API`](codecs/bin_py3/README.md) describes how to perform conversion
 between the binary TLV and Python dictionary.
 
 [`PHP API`](codecs/bin_php/README.md) describes how to use the library in
 PHP language (PHP v8 works). Three modes are available:
 - schema unaware binary TLV reading and writing.
 - schema aware binary TLV reading and writing with schema checking.
 - full schema aware conversion between binary TLV and PHP data structures.
 
## Sample Schema file
 
 ```
 
# Sample schema file
 
$include another_schema_file.schema  # include the file into root name space
 
person : COLLECTION
  # this is comment line, that does describe the item person
  # another comment line to the item person
  # person defines only type alias to COLLECTION and opens new name space
   
  $include relative/path/to/schemafile.schema
   
  $include /or/absolute/path/to/schemafile.schema
person : END

this_is_item : SINT32 = 1
  # the item is instance at root scope with instance number 1
  # 'this_is_item' is name of the item
  # 'this_is_item' is type alias to SINT32 at the same time
  
param_id : COLLECTION
  width : FLAG = 1
  height : FLAG = 2
  depth : FLAG = 3
: END

parameters : COLLECTION
  param_id.width  # name 'width', item 1 and type FLAG is derived from param_id.width
  param_id.height : UINT32  # name 'height' and item 2 are derived, but type is changed to UINT32
  param_id.depth : UINT32 = 4  # name 'depth' is derived but type and item number are changed
parameters : END

set : COLLECTION = 2
  # Remote Procedure Call 'set'
  # It is requested to set value of a parameter
  # will be encoded in JSON as an object
  #   { "set":{"width":True,"height":102,"depth":43} }
  # note, when flags are placed into json object, they are encoded as booleans with value 
  # which does not matter. Suggest to use True as the existence of flag is important.
  # So it would mean that the flag does exist.
  parameters.width
  parameters.height
  parameters.depth
  something_else : UTF8 = 100 # note that 1,2,4 are used by width,...
  id : person.name = 101 
    # the primitive type referenced by person.name is used and named id
    # scope reference starts from root scope
:END

get : VARIADIC = 3
  # Remote Procedure Call 'get'
  # It is requested to respond with parameter values without changing the parameters
  # will be encode in JSON as an array
  #   { "get":["width","height",{"something_else":"Hello Dolly"},{"depth":29},"width"] }
  # Note when flags are placed into json array, they are plain tag strings.
  # Other items with value must be enclosed into own anonymous object.
  # Items may be repeated since it is orderly list of individual items.
  param_id.width
  param_id.height
  parameters.depth
  set.something_else
:END

response : parameters = 4
  # The response message to 'set' and 'get' message
  # Contains accepted values for the parameters

 ```
 
## Schema Description

Idea of this schema is to be absolutely as simple and small as possible and at the same time to provide
enough flexibility to define messages for Machine to Machine communication.

### Basic principles

The element is described with following one-liner. Only multi-line item can be the comment.

```
<scope.name> : <scope.type> = <instance> # <comment>
```

- Order of the elements is not important from the point of view of schema. 
For embedded devices with little memory and no dynamic memory management it turns to be crucial 
to have the elements in known order when multiple elements are required for performing an operation. 
The element may be missing but missing in order. 
The schema architect shall keep that in mind and keep the order consistent when modifying the schema.

- All elements are optional. Requirement for existence is not defined by the schema but is defined
by the application the schema is used for.

- Named item is defined when the instance number is provided and is bigger than 0. 

- Every item has type alias to its type. 
  The alias has the same name as is the name of element.
  The scope of the alias is the scope of the element.

- If scoped name or scoped type is used, they must have been declared earlier in the schema.

- Element with scoped name inherits all attributes of the referenced alias, except the comment and scope. 
  The type and instance number can be over written.
  
- Name must be unique inside scope.

- Instance number must be unique inside scope.

- Reserved type names shall not be scoped.

- Recursion is not important from the point of view of schema. Schema itself can handle it easily.
On software, it becomes expensive to have generic solution of recursive data structure.
Therefore this schema does disable reusing inside any level in sub-scope a type that is also 
one of the parents for the sub-scope.
In other words: referencing to itself is reported as an error during schema checking.
To solve such requirements, implement the pointers or references at the level of application.
For example, a person has field name and spouse, where spouse is again a person.
It is possible to describe this in schema but is turning into message with infinite length when
not handled through referencing, because 
``me:person("Man",'has a' spouse:person("Woman", spouse:person("Man", spouse:Person(...))))``.

### Primitive Types
Primitive types are types that map to computer memory model.

**FLAG** Primitive notion of existence of information. May be handled as boolean with value 
true when it does exis and false otherwise.

**BOOL** Boolean type that maps to binary information [False,True] or [0,1].

**UINT8**, **UINT16**, **UINT32**, **UINT64** Unsigned integer schema constraints.
Simple-TLV encodes their values with its variable-length unsigned TV representation;
the declared width sets the accepted numeric range, not a fixed wire byte count.

**SINT8**, **SINT16**, **SINT32**, **SINT64** Signed integer schema constraints.
Simple-TLV uses its sign-extending variable-length signed TV representation, while the
declared width defines the accepted range.
The full `SINT64` schema range is −2⁶³ through 2⁶³−1. The current JavaScript codec
uses `Number`, not `BigInt`, and can represent only the safe-integer subset
−(2⁵³−1) through +(2⁵³−1). It rejects out-of-range wire values such as −2⁶³;
this is a JavaScript codec limitation, not a schema or Simple-TLV limit. Its
`UINT64` support has the same safe-integer ceiling.

**FLOAT32** IEEE-754 binary32 floating point number.

**FLOAT64** IEEE-754 binary64 floating point number.

**UTF8** Human readable string encoded in Unicode UTF-8 binary format..

**BLOB** Any kind of continuous binary data. The application shall know what it is..


### Complex Types

Complex types are collection of items with primitive or complex types.
Two complex types are defined with element that opens scope: **COLLECTION** and **VARIADIC**. 

```
<name> : COLLECTION = <instance>
```

or

```
<name> : VARIADIC = <instance>
```

Scope is closed with **END** as type name.

```
<name> : END
```
END with name must close exactly the scope with the name. To close any scope:

```
:END
```

#### VARIADIC

Variadic array is the most basic form of communication- a sequence of messages in mixed order and over time
the messages will repeat. The order how they appear may be important for the application.
Use VARIADIC when you need to define array of items. The root scope is of type VARIADIC. 
You may think that this wiki sheet is VARIADIC array of headings and paragraphs.
Elements under variadic are meant to be handled one by one, therefore the order of elements in
schema shall not be considered important.

#### COLLECTION

Collection is similar to variadic array, except inside the COLLECTION items may appear only once.
If the element appears more than once, it decoder implementation specific which value will be 
used. Order of schema shall be followed for elements inside COLLECTION of binary message.
Elements may be missing but are missing in order.

#### Simple sequences

Put square brackets around a declared item name to allow zero or more occurrences
of that item without opening another scope:

```schema
samples : COLLECTION = 1
  [values] : UINT16 = 2
  unit : UTF8 = 3
samples : END
```

The binary contains one ordinary tag-2 item for each `values` element; the brackets
do not appear in the wire tag or the JSON/Python/PHP key. For example, `values=10`,
`unit="V"`, `values=20` decodes to `{"values":[10,20],"unit":"V"}`.
Inside a `COLLECTION`, all occurrences accumulate in binary encounter order, even
when other members intervene. They are not duplicate-member errors in strict mode.

Inside a `VARIADIC` (including the root message), an uninterrupted run of the same
declared sequence member is one list occurrence. A different same-scope item starts
a new run. A same-scope TL control also ends a run, so `A=10, A=20, TL(0), A=30`
decodes as two consecutive `A` lists, `[10,20]` and `[30]`. A TL inside a nested
item does not split the enclosing run. Empty lists emit no items and cannot be
distinguished from an absent optional member in the binary.

Brackets modify a concrete occurrence, not its reusable type alias. Thus
`origin : Point = 2` is single-valued and `[path] : Point = 3` is a sequence,
even if the original `Point` declaration used brackets. The generated flat-tree
type field keeps the base type and adds the sequence modifier; see the
[binary codec description](codecs/README.md#simple-sequence-members).

#### Choosing a simple sequence or VARIADIC

The two forms sometimes produce exactly the same application data. Consider these
alternative schemas, each used on its own:

```schema
# A: repeated one-field records
[points] : COLLECTION = 1
  x : UINT8 = 1
points : END
```

```schema
# B: one ordered stream of fields
points : VARIADIC = 1
  x : UINT8 = 1
points : END
```

For two values, both decode to the JSON value
`[{"points":[{"x":1},{"x":2}]}]`. Python uses the same nesting of lists and
dictionaries; the PHP message converter uses numerically indexed and associative
arrays, `[['points' => [['x' => 1], ['x' => 2]]]]`. This overlap requires each
`COLLECTION` occurrence to contain exactly one non-`FLAG` member: a `FLAG` in a
`VARIADIC` becomes a name string, not a one-entry object.

The schema language does not prescribe binary size. With the current
[simple-TLV codec](codecs/README.md), including the final root `TE`, the two
representations above are:

| Choice | Wire items in hexadecimal | Bytes |
| --- | --- | ---: |
| A: sequence of `COLLECTION` | `07 0501 00 07 0502 00 00` | 9 |
| B: one `VARIADIC` | `07 0501 0502 00 00` | 7 |

Here `07` opens a scope, `0501` and `0502` are the `x` values, and `00` closes a
scope or the root message. With one element the sizes tie. For *n* nonempty
one-field elements, B saves (*n* − 1) scope openings and endings; in this
one-byte-tag example that is `2 × (n − 1)` bytes. This is not a general claim
that a `VARIADIC` is smaller than every simple sequence: a sequence of primitive
values needs no per-element scope, but it also has a different native shape.
For example, `[values] : UINT8 = 1` represents
`[{"values":[1,2]}]` as `0501 0502 00` (5 bytes). A
`values : VARIADIC = 1` containing `value : UINT8 = 1` instead represents
`[{"values":[{"value":1},{"value":2}]}]` as `07 0501 0502 00 00`
(7 bytes). These are related lists, not identical JSON values.

Choose a simple sequence when the application wants one homogeneous list under
a named member, especially a list of primitive values, or when each element is
a record that may have several fields. Choose a `VARIADIC` for an ordered stream
of independently tagged items, possibly of different types; for the one-field
records above it also avoids repeated scope markers. The choice affects future
evolution: A can add another field to each point without changing the list's
shape, whereas B would produce a separate list entry for that field. A simple
sequence inside a `COLLECTION` also groups its values by key, so interleaving
with other keys is not retained in the decoded object; a `VARIADIC` retains
item order. Finally, an empty simple sequence has no wire item and decodes as
absence, while an explicitly present empty `VARIADIC` can be represented by
its opening and closing scope markers.

## Tricks and Tips

### ENUMERATIONS

You may wonder, why *ENUM* is excluded? It seems like the *ENUM* is not needed for this schema style.
Instead of *ENUM* use *VARIADIC* of items with type *FLAG* and keep it to have only one item inside . 
This schema does not try to define exactly what kind of integer values are allowed to be used.

```
MyEnumeratedItem : VARIADIC = 1
  first_value_option : FLAG = 1
  second_value_option : FLAG = 2
  third_value_option : FLAG = 3
:END
```

In binary this would be ``0x07,0x04,0x00`` and it means that my enumerated item has value 1 i.e. 
the first_value_option.
In json it will look like ``MyEnumeratedItem:["first_value_option"]``.
In reality the my enumerated item is like selection set of predefined items with special case of only 
one selection and others are ignored.
When instead of VARIADIC the COLLECTION would be used, then binary would look the same, 
but the json will look like ``MyEnumeratedItem:{"first_value_option":True}``.

### Subset of Schema

In situation where there is huge data server with a lot of interfaces, different messages e.t.c.
The schema description itself may contain millions of items.
Yet a small micro-controller unit does not have enough memory to hold all the description and
does not have need for it. Only a small subset of the server's interface is required.
For the small micro-controller project a following trick does exactly extract the parts of
server's huge schema that the micro-controller needs for its functions.

```
ServerCapabilities : COLLECTION
	$include path/to/server/schemafile-1.schema
	$include path/to/server/schemafile-2.schema
ServerCapabilities : END

ServerCapabilities.TemperatureService

```

The above schema file produces flat tree information only the ``TemperatureService``.
In the sample above the server schema file must describe the ``TemperatureService`` and must 
assign the tag id for it.
In this small schema extract file, we define anonymous type ``ServerCapabilities`` and
include all server schema definitions there. Since the ``ServerCapabilities`` does not have
tag assigned, none of its siblings will be included in flat tree.
With the line ``ServerCapabilities.TemperatureService`` we tell that we will fully reuse
the item description from the server schema definitions. All is copied over: the name, 
tag id, type, descriptions. Also subtypes will be included. When even then the service is
too big, then it is possible to override the service and include only needed parts in it:

```
ServerCapabilities : COLLECTION
	$include path/to/server/schemafile-1.schema
	$include path/to/server/schemafile-2.schema
ServerCapabilities : END

ServerCapabilities.TemperatureService : COLLECTION
	ServerCapabilities.TemperatureService.OnlyNeededItem
:END

```


## Development Roadmap.

SchemaTools contains set of utils to work with schema:

```
[x] Schema Checker (Python3)
[x] Flat tree compiler,
[x] Flat tree export for C,
[x] Flat tree export for PHP,
[x] Flat tree export for javascript & Python in json

[x] Python dict validator in Python3
[x] Binary codec for Python3
[x] Binary <-> dict for Python3

[x] Binary codec for C
[x] Binary validator for C

[x] Binary codec for PHP
[x] Binary <-> object converter for PHP
[x] Binary validator for PHP

[x] Binary codec for javascript
[x] Binary <-> JSON for javascript
[x] JSON validator in javascript
```
 
 It is work in progress: (100%) 16/16.
 
### simple_tlv branch

The schema language does not prescribe a TLV layout or any other binary encoding. A
schema may be used with multiple wire formats. The purpose of the `simple_tlv` branch is
to implement one particularly lean TLV encoding while keeping those wire-format choices
out of the schema definition.

The lean codec removes fixed-length integer encodings and compresses integers.
It uses a read-one-message/write-another-message workflow. 
Its wire format is specified in [`codecs/README.md`](codecs/README.md).

## License
 
Copyright (c) 2021, Tauria Ltd <peeter@tauria.ee> All rights reserved.

Redistribution and use in source and binary forms, with or without modification, 
are permitted provided that the following conditions are met:

  *  Redistributions of source code must retain the above copyright notice, this 
     list of conditions and the following disclaimer.

  *  Redistributions in binary form must reproduce the above copyright notice, 
     this list of conditions and the following disclaimer in the documentation 
     and/or other materials provided with the distribution.

  *  Neither the name of the Tauria nor the names of its contributors 
     may be used to endorse or promote products derived from this software without 
     specific prior written permission.

THIS SOFTWARE IS PROVIDED BY TAURIA AS IS AND ANY EXPRESS OR IMPLIED 
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY 
AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL TAURIA 
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL 
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; 
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY 
OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR 
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE 
POSSIBILITY OF SUCH DAMAGE. 
