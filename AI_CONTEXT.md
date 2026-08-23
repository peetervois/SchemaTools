# SchemaTools handoff

## Goal

Maintain SchemaTools as an encoding-independent schema description system and provide
matching lean Simple-TLV codecs in C, PHP, JavaScript, and Python 3. The current C
focus is a small, append-only, scope-local iterator and a schema-aware flaterator.

## Current repository state

- Repository: `/home/peeter/Projektid/Tauria/SchemaTools`, branch `master`.
- HEAD: `3c098a8 Rename the callback API, add manual tsch_flater_write_scope() and
  tsch_flater_write_end()`.
- The staged scope-writing and schema-tree separation task is complete through Stage 5.
  Current uncommitted work updates the C README, public header documentation, this
  handoff, and generated Doxygen for the stable API; its completed `AI_TASK.md` is removed.
- There are no current `FIXME` or `TODO` markers under the codec source directories.

## Core format and design decisions

- Simple-TLV has item forms `TF`, `TV`, `TLV`, and `TC`; their low two tag bits are
  `0`, `1`, `2`, and `3`. `TE` is the zero `TF` item and terminates a nested scope.
- `TC` has no length. A nested scope terminates with readable `TE`; root-message
  termination remains the application's responsibility.
- Schemas are encoding-independent and also describe JSON and Python message shapes.
  Simple-TLV is one concrete codec.
- Codec writing is append-only. Every writable buffer has an automatic trailing `TE`.
  Failed appends and schema writes roll back the iterator and buffer state.
- `tsch_iter_t` represents one scope only. `tsch_iter_enter_scope()` enters an existing
  input TC. `tsch_iter_write_scope(&child, &parent, tag)` atomically appends and enters a
  new output TC, returning the child already positioned on its empty TE. Both paths hide
  one trailing parent byte, accumulating the required nested-scope reduction without a
  stored depth counter.
- `tsch_treeiter_t` independently navigates one schema flat-tree scope. Its lookup methods
  search only direct children, skip subtrees, preserve position on failure, and require no
  binary iterator, flaterator, callback, or dynamic collection storage.
- `tsch_flater_t` combines one `tsch_iter_t` and one `tsch_treeiter_t`; every valid
  flaterator has real binary storage. The former NULL-buffer schema-lookup mode and the
  separate `scope`, `idx`, and `row` members are gone.
- The C flaterator is schema-aware and callback-driven. Unknown items are reported and
  skipped. Permissive policy accepts collection duplicates; strict policy confirms and
  skips them. Variadics allow repeats. Strictness is not stored as a boolean.
- The public permissive and strict callbacks implement the default policies; custom C
  callbacks can delegate through the `va_list` variants. Every confirmed diagnostic
  sets sticky `root->has_errors`, independently of callback veto, and
  `tsch_flater_reset_errors()` starts a new diagnostic period.
- Public identifiers use `tsch_*` / `TSCH_*` / `tschema_*`; legacy `tausch_*` names
  have been renamed except for explicitly identified private compatibility remnants.

## Relevant C implementation

- `codecs/bin_c/src/tschema_iterator.h/.c`
  - Data: `tsch_blob_t`, `tsch_iter_t`, `tsch_size_t`, and Simple-TLV constants.
  - Raw iterators accumulate `MISSING`, `CLAMP_MIN`, `CLAMP_MAX`, and `MALFORMED`
    status bits; `tsch_iter_reset_status()` clears only those diagnostics.
  - Input: `tsch_iter_init_input()` and `tsch_iter_next()`.
  - Output: `tsch_iter_init_output()`, `tsch_iter_append()`, atomic
    `tsch_iter_write_scope(&child, &parent, tag)`, and
    `tsch_iter_write_end(&child, &parent)`.
  - Scoping: `tsch_iter_enter_scope()` and `tsch_blob_slice()`.
  - Removed obsolete predicates: `tsch_iter_is_null()` and `tsch_iter_is_scope()`.
- `codecs/bin_c/src/tschema_treeiter.h/.c`
  - Data: `tsch_flatrow_t` and schema-only `tsch_treeiter_t` state (`row`, `idx`,
    `first`, and `scope_type`).
  - Navigation: init/reset/next, explicit child entry, and current-scope name/tag lookup.
- `codecs/bin_c/src/tschema_flaterator.h/.c`
  - Data: `tsch_schema_t` and `tsch_flater_t`, which owns matching binary and tree
    iterators plus callback/root/error and duplicate-tracking state.
  - `tsch_flater_init_input()` and `tsch_flater_init_output()` take an error callback;
    NULL selects permissive policy. Public permissive/strict variadic and va_list
    callbacks are available for delegation.
  - Every diagnostic propagates through `flat->root` to sticky `has_errors`;
    `tsch_flater_reset_errors()` clears it explicitly.
  - `tsch_flater_enter_scope()` enters existing input scopes. Manual output uses atomic
    `tsch_flater_write_scope(&child, &parent, name)` and
    `tsch_flater_write_end(&child, &parent)` with matching parent/child ownership.
  - `tsch_flater_scope_creator()` is the callback-based transactional helper;
    `TSCH_FLATER_WRITE_SCOPE` calls it. Manual scope management intentionally does not
    roll back an already opened scope after a later application write fails.
  - Flaterator navigation, typed read/write wrappers, validation, conversion helpers,
    and transactional rollback are implemented here.
- `codecs/bin_c/test/test_buf.c`, `test_flater.c`, and `test_allitems.c`
  cover malformed input, append capacity/rollback, raw and schema-aware atomic scope
  lifecycle, nested COLLECTION/VARIADIC writing, tree-only navigation, slices, TLV sizes,
  schema tag names, strict/permissive behavior, float evolution, and signed-integer to
  float writes.

## Numeric rules

- Schemas use `UINT8`, `UINT16`, `UINT32`, `UINT64`, `SINT8`, `SINT16`, and
  `SINT32`, `SINT64`. `UINT`, `SINT`, and `FLOAT` are no longer built-ins but remain
  legal user-defined schema names. The Simple-TLV integer wire encoding is unchanged.
- Reads and writes clamp to schema/destination boundaries and report only the most
  restrictive active boundary. Permissive policy accepts clamps; strict policy vetoes
  them. A vetoed read still publishes its clamp, while a vetoed write rolls back.
- C reports a fitting fixed-width source wider than the schema through
  `SOURCE_TYPE_WIDER`. Dynamic-language codecs do not.
- Callback reasons distinguish schema and destination lower/upper clamps, a wider C
  source type, omitted false `FLAG`, malformed and schema-unknown items, and the
  collection duplicate policy probe. Reads publish a clamped value even when policy
  vetoes it; vetoed writes roll back.
- Schema types use explicit `FLOAT32` and `FLOAT64`; `FLOAT32` keeps the former
  `FLOAT` type code and `FLOAT64` immediately follows it. Later type codes were moved
  consistently in generated schemas and all language implementations.
- Writes follow the schema-declared width. Reads accept either wire float width through
  either declared float type to support schema evolution.
- Integer conversions check range and signedness. Float-to-integer conversion may drop
  fractional bits. Integer-to-float and float-width conversion accept representable
  rounding but must retain the integral part; finite overflows clamp to finite extrema.
- NaN is omitted on encoding and skipped on decoding. `+/-inf` encode as the target
  width's largest/smallest finite value. Empty scopes are still encoded when all child
  values are omitted.

## Other language codecs

- `codecs/bin_php/src/Iterator.php` and `Flaterator.php` implement scope-local raw and
  schema-aware iteration. `decoder.php` / `encoder.php` convert a whole message to and
  from PHP native structures. Collections are associative arrays; variadics are ordered
  arrays. `tlvdump.php` prints an indented, schema-aware diagnostic dump.
- `codecs/bin_js/src/codec.js` exports CommonJS `encode()` / `decode()` and also exposes
  `window.TschCodec` when directly included in a browser. It uses `Uint8Array`, safe
  JavaScript numbers, and schema JSON generated by `schemacheck.py`.
- `codecs/bin_py3/` contains the Python 3 Simple-TLV codec and allitems tests. Python
  uses native dictionaries, lists, and `bytes` for conversion data.
- PHP, JavaScript, and Python expose matching optional error callbacks and
  strict/permissive default policies. Exceptions from application callbacks propagate
  unchanged.
- `schemacheck.py --json {full,no-desc,off}` generates flat schema JSON. `no-desc` is
  used for committed cross-language test outputs; JSON has no `no-name` mode.

## Tests and coverage

- The latest C coverage run reported **693 checks, 0 failures**. CTest's `1/1`
  counts test executables, not individual checks. Source-only coverage is **87.9%**
  lines, **100.0%** functions, and **71.1%** branches.
- C coverage is generated with:

  `cmake --build codecs/bin_c/test/build --target coverage`

  It runs verbose CTest and writes HTML to
  `codecs/bin_c/test/reports/bin_c_test/index.html`. The gcovr filter covers only
  `codecs/bin_c/src/`; generated report files are tracked output.
- Fedora installation command for coverage: `sudo dnf install gcovr`.
- JavaScript tests run with `codecs/bin_js/test/run_tests.sh` (8 codec and 32
  allitems checks). PHP tests run with `codecs/bin_php/test/run_tests.sh` (46 raw,
  12 flaterator, 4 conversion, and 18 allitems checks). Python tests run with
  `codecs/bin_py3/test/run_tests.sh` (8 codec and 32 allitems checks). The schema
  structure suite currently passes all 38 checks.
- Allitems cross-language tests use committed literal hexadecimal reference messages.
  They cover nested collections/variadics, multibyte tags, both float widths, evolution
  reads, NaN/infinity, and cross-language byte equality.

## Coding and review conventions

- Work through one FIXME topic at a time so changes can be reviewed separately.
- C code follows a MISRA-oriented style: one final return where practical, local `bool
  ok` for success flows, fully parenthesized compound boolean operands, and mandatory
  braces. A one-line block is allowed only when the complete statement fits; otherwise
  `{` starts on its own line. Prefer readable lines up to about 240 columns.
- Modify handwritten source first. Do not hand-edit generated schema C/JSON/PHP files
  or coverage HTML; regenerate them when their inputs change.

## Open items / checks worth doing next

1. Consider whether the raw `tsch_iter_write_end(..., NULL)` form is still useful now
   that normal manual scope ownership retains and advances the parent.
2. Run C tests and coverage with the intended Fedora 42 compiler/toolchain; inspect all
   warnings, including the existing executable-stack linker warning from test code.
3. Audit any remaining private legacy naming (for example `v_tausch_flater_go_to`) and
   decide whether it is intentional.
4. Keep cross-language edge-case tests aligned whenever schema types or Simple-TLV
   conversion rules change.

The tracked C API documentation in `codecs/bin_c/doc/html/` was regenerated with
Doxygen 1.14.0 after the tree-iterator and scope-writing API work. Its portable
`Doxyfile` reads only `codecs/bin_c/README.md` and `codecs/bin_c/src/`, excluding tests,
build products, and coverage output. Regenerate it from `codecs/bin_c/doc/` with
`doxygen Doxyfile`.

## Handoff update rule

Keep this file concise and current. Include the goal, findings, relevant files and
data structures, decisions, completed work, unresolved issues, assumptions requiring
verification, and recommended next steps. Do not modify unrelated files while updating
the handoff.
