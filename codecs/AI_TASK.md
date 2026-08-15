## AI task to perform

- Use `PRT` as the project-root acronym.
- `PRT/test/allitems.schema` is the shared all-codec test schema. Its intentionally
  high scalar tags test multibyte tag encoding.
- Add committed generated allitems schema outputs and allitems tests to C, PHP,
  JavaScript, and Python 3. Generate schemas without descriptions: `--json no-desc`
  and `--C=no-desc`.
- Each test contains readable input and a literal expected hexadecimal message. Hex
  whitespace separates complete TLV items only; there are no spaces within an item or
  blob payload. All language encoders must produce identical bytes.
- JavaScript uses JSON-shaped arrays/objects and BLOB byte arrays. Python uses native
  dictionaries with `bytes` BLOB values. PHP output is also shown as a PHP dictionary;
  PHP BLOB values remain binary strings. In a variadic a FLAG is its name string; in a
  collection it is `true`.
- C uses the reference hexadecimal bytes for iterator and flaterator decoding and uses
  the flaterator to encode and verify the same bytes. It does not parse JSON.

### Float-width design

- Replace generic `FLOAT` with the only schema spellings `FLOAT32` and `FLOAT64`.
  Add corresponding explicit `TSCH_<type>` names and generated schema type values.
- Schema width controls writing: FLOAT32 always emits four bytes and FLOAT64 always
  emits eight bytes. Native values are converted as needed.
- On reading, the TLV payload width is authoritative. Either four- or eight-byte float
  values are accepted through either declared schema width for field-evolution support.
  FLOAT32 wire values widen exactly; FLOAT64 values are not narrowed in JS/Python/PHP.
  C converts directly from the wire width to the caller's `float` or `double`.
- Float64-to-float32 C conversion is allowed when finite values have equal
  truncation-toward-zero integral parts. Fractional and integer rounding are allowed
  for writes; finite out-of-range values clamp to the relevant signed finite maximum.
- NaN is absent from the wire: writers omit only that item, retaining an otherwise
  empty collection/variadic scope. Infinity clamps to the largest/smallest finite value
  of the schema width. Decoders omit NaN items and clamp infinity. Python validation
  accepts NaN and infinity so codec behavior can apply these rules.

### Allitems messages and assertions

- The first independent complete message is a root variadic sequence with repeated
  flags and fields including `test_float32: 12.345` and
  `test_float64: 12.345678901234567`, UTF-8 `abcdöäõüøå`, and the specified blob.
  FLOAT32 comparisons use tolerance `±0.0005`.
- The second independent message is `{ "test_variadic": ["a_flag", "a_flag",
  "a_flag"] }`.
- The third independent message is `{ "test_collection": {"a_flag": true,
  "a_bool": false, "a_sint": -456} }`.
- Add a fourth root-variadic message containing NaN, `+infinity`, and `-infinity` for
  each of FLOAT32 and FLOAT64. It must verify writer omission/clamping and manually
  written wire NaN/infinity decoding.

### Resolved evolution details

- `FLOAT32` retains the former `FLOAT` type code 5 and `FLOAT64` uses the consecutive
  type code 6. The later flat-tree type codes follow it in order. Used schema tag
  numbers remain unique in their scope indefinitely.
- Nested allitems COLLECTION and VARIADIC scopes contain both `a_float32` and
  `a_float64`.
- Tests explicitly decode FLOAT64 wire data through FLOAT32 schema and FLOAT32 wire
  data through FLOAT64 schema, without requiring the application to ask again.
