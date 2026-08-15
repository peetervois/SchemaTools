
### Tasks to perform

- user acronym PRT as project root folder
- place javascript library files into folder PRT/codecs/bin_js/src/
- place javascript library tests into folder PRT/codecs/bin_js/test/
- use nodejs for executing tests
- investigate PRT/AI_CONTEXT.md
- investigate PRT/codecs/README.md for simple_tlv wire message coding
- implement into PRT/schemacheck.py export of schema into json object file.
  - update documentation README.md about the command line switches
    - use `--json {full,no-desc,off}`; JSON has no `no-name` mode
    - filename shall be generated as for other languages, wit ext .json
  - the object shall be structurally similar to the PHP object
  - the json format is generally like this for binary <-> json conversion
    - the VARIADIC is array [ ]
    - the COLLECTION is associative object { }
    - inside the VARIADIC shall be anonymous associative objects like
      [ { 'truth':true }, { 'collectionlike':{ 'a':1, 'b':2 }} ]
      anonymous associative object can have only one item inside
      FLAG can be [ 'flaglike', 'anotherflag' ]
- implement javascript library with 2 public functions
  - decode( json_schema, binary_message ) -> json_array
  - encode( json_schema, json_array ) -> binary_message
  - use CommonJS exports for Node.js (`require` / `module.exports`)
  - support direct browser `<script>` inclusion by exposing the same API through a global object
    (for example, `window.TschCodec.decode()` and `window.TschCodec.encode()`); a bundler is not required
  - let binary message be Uint8Array
  - do nto use bigint
  - in javascript use strict validation
  - unknown items shall be skipped which also means they are rejected. it is 
    impossible to work with them in conversion format when they are not described
    in schema. it would be beneficial to log them how they are, like binary tagid
    and LC field, in json the 'tagname'.
  - on malformed messages, log error and return null.
  - VARIADIC item order shall always exactly preserved in any conversions. 
    the order of items carries important information.
- write PRT/codecs/bin_js/README.md with content of how to use the js library
- write tests for the bin_js library
  - some schemas for testing can be found from PRT/test, use these as samples
  - we also commit the generated jsons for analysis
  - do place for js tests the schemas into bin_js/test folder
- write shell script to run the tests, which
  - will generate test schemas to json
  - will invoke nodejs to run the tests
- compact ai context when a subtask is finished
- blob shall appear as byte array
- using console error for error messages
- strict mode shall always accept first duplicate in collection.
- duplicates in variadic are fundamental design of the wire data format.
- generated schema JSON use the same naming and field layout as tschema_*.php, 
  including descriptions and names, it shall be possible to exclude descriptions.
  names are mandatory for binary <-> json conversion.
- if the --out-path is not given the files are generated into same folder where
  the schema files are. files are overwritten without questioning.
-  Number.MAX_SAFE_INTEGER and like will make decoding fail and return null
- there are no required collection members, membres in collection may be absent
  or in any other order than written into schema.
- invalid UTF-8 shall result in bad looking string, like text with typos.
- extra fields not described in schema shall be rejected, but message parsing shall continue.
- use `--json no-desc` when descriptions are not needed
-  console.error include skipped unknown items as warnings
- use window.TschCodec.
- a TLV float where the schema expects UINT—should conversion
     log an error and return null
- missing root level TE shall be accepted when the input buffer
     ends exactly at the message boundary
-  encode() validate that byte-array values contain only integers in the range 0..255, and
     return null on invalid values
- we shall always accept non-canonical VLUINT-s. They can be used for some
  message generation simplification on very restricted resourced microcontrollers.
  
  
