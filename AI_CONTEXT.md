# SchemaTools handoff (2026-09-28)

## Goal

Maintain SchemaTools as an encoding-independent schema description system and matching
lean Simple-TLV codecs in C, PHP, JavaScript, and Python 3. Changes to schema syntax or
wire semantics must preserve a coherent meaning across those implementations.

## Current repository state

- Branch `master`, HEAD `7d937f9` (`testing of max size negatie VLSINT.`); the worktree
  was clean when this handoff was refreshed. This file and the new project skill are
  the changes in the current task; do not infer future worktree state from this note.
- Recent commits implemented TL (`b1b6c00`), `[sequence]` (`3d7b103`), the PHP empty
  BLOB fix (`f9fdaf4`), and signed-integer boundary tests (`7d937f9`).
- No `AI_TASK.md` remains. No `FIXME` or `TODO` is under codec source; the remaining
  `schemacheck.py` TODO concerns printing licence information.

## Core format and design decisions

- Simple-TLV has item forms `TF`, `TV`, `TLV`, and `TC`; their low two tag bits are
  `0`, `1`, `2`, and `3`. `TE` is the zero `TF` item and terminates a nested scope.
- `TL` is the reserved tag-zero TV-shaped control (`01 VLUINT(length)`). It supplies
  an optional same-scope skip hint and always delimits a simple-sequence run in a
  VARIADIC, including at the anonymous root. A writer may reserve and patch a fixed
  VLUINT width without resizing; safe reading does not trust TL-based jumps by default.
- `[name]` is a concrete-member occurrence modifier, not a new base type or wire form.
  In a COLLECTION all occurrences accumulate in encounter order; in a VARIADIC each
  contiguous run is distinct and same-scope TL separates adjacent runs. Empty simple
  sequences emit no item. The compact C flat-tree type uses bit `0x20`; JSON/PHP flat
  trees use optional `sequence: true`.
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
  - TL: `tsch_iter_trust_tl()` opts into trusted skip navigation;
    `tsch_iter_write_tl()`, `tsch_iter_reserve_tl()`, and `tsch_tl_patch()` write or
    patch controls. TL is still a sequence boundary when skipping is disabled.
  - Removed obsolete predicates: `tsch_iter_is_null()` and `tsch_iter_is_scope()`.
- `codecs/bin_c/src/tschema_treeiter.h/.c`
  - Data: `tsch_flatrow_t` and schema-only `tsch_treeiter_t` state (`row`, `idx`,
    `first`, and `scope_type`).
  - Navigation: init/reset/next, explicit child entry, and current-scope name/tag lookup.
  - Decoded rows expose the sequence occurrence modifier.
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
  - `tsch_flater_trust_tl()` controls its embedded iterator; flaterator navigation
    preserves TL/unknown-item sequence boundaries.
- `codecs/bin_c/test/test_buf.c`, `test_flater.c`, and `test_allitems.c`
  cover malformed input, append capacity/rollback, raw and schema-aware atomic scope
  lifecycle, nested COLLECTION/VARIADIC writing, tree-only navigation, slices, TLV sizes,
  schema tag names, strict/permissive behavior, float evolution, and signed-integer to
  float writes, TL and simple sequences for all base types, and fixed SINT16/32/64
  minimum-value wire vectors.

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
- SINT16_MIN, SINT32_MIN, and SINT64_MIN have independent golden-wire encode/decode
  tests: signed TV payloads are `80807e`, `8080808078`, and nine `80` bytes followed
  by `7f`, respectively. JavaScript uses `Number` and cannot represent the full
  SINT64/UINT64 range beyond `Number.MAX_SAFE_INTEGER` exactly.

## Other language codecs

- `codecs/bin_php/src/Iterator.php` and `Flaterator.php` implement scope-local raw and
  schema-aware iteration. `decoder.php` / `encoder.php` convert a whole message to and
  from PHP native structures. Collections are associative arrays; variadics are ordered
  arrays. `tlvdump.php` prints an indented, schema-aware diagnostic dump.
- `codecs/bin_js/src/codec.js` exports CommonJS `encode()` / `decode()` and also exposes
  `window.TschCodec` when directly included in a browser. It uses `Uint8Array`, safe
  JavaScript numbers, and schema JSON generated by `schemacheck.py`. Its complete-message
  decoder parses TL safely without trusted jumps.
- `codecs/bin_py3/` contains the Python 3 Simple-TLV codec and allitems tests. Python
  uses native dictionaries, lists, and `bytes` for conversion data.
- PHP, JavaScript, and Python expose matching optional error callbacks and
  strict/permissive default policies. Exceptions from application callbacks propagate
  unchanged.
- PHP's raw iterator has opt-in `trust_tl()`; PHP, JavaScript, and Python expose TL
  encode/patch helpers. Their full-message codecs implement the same `[sequence]`
  grouping while retaining each language's native object/array conventions.
- `schemacheck.py --json {full,no-desc,off}` generates flat schema JSON. `no-desc` is
  used for committed cross-language test outputs; JSON has no `no-name` mode.

## Tests and coverage

- Verified on 2026-09-28 without regenerating schemas: C **797 checks, 0 failures**;
  PHP raw/flaterator/conversion/allitems **80/19/6/80 checks, 0 failures**;
  JavaScript codec/allitems **13/91 passed**; Python codec/allitems **13/93 passed**;
  `python3 test/test_sequence_schema.py` passed (it deliberately prints one error for
  a rejected invalid declaration). These counts are observations, not stable targets.
- `cmake --build codecs/bin_c/test/build --target bin_c_test` builds C; run
  `codecs/bin_c/test/bin/bin_c_test` or verbose CTest to see the internal check count.
  CTest's `1/1` counts executables, not assertions. **C and PHP test harnesses may
  exit 0 while reporting failed checks**, so inspect their printed failure counts.
- PHP: `codecs/bin_php/test/run_tests.sh`. JavaScript and Python:
  `codecs/bin_js/test/run_tests.sh` and `codecs/bin_py3/test/run_tests.sh`; these
  regenerate device-info JSON fixtures before tests. Schema occurrence tests:
  `python3 test/test_sequence_schema.py`.
- For C coverage use `cmake --build codecs/bin_c/test/build --target coverage` when
  coverage is requested; it writes tracked HTML under `codecs/bin_c/test/reports/`
  and filters to `codecs/bin_c/src/`. `testit.sh` additionally removes and recreates
  the C build and binary directories, so do not run it casually. The old 87.9% line
  coverage figure was not revalidated during this refresh.
- Cross-language allitems tests use literal hexadecimal reference messages for
  nested scopes, multibyte tags, float widths/evolution, non-finite values, TL,
  sequences, zero-length BLOB, and signed minimum-value boundaries.

## Coding and review conventions

- Work through one FIXME topic at a time so changes can be reviewed separately.
- C code follows a MISRA-oriented style: one final return where practical, local `bool
  ok` for success flows, fully parenthesized compound boolean operands, and mandatory
  braces. A one-line block is allowed only when the complete statement fits; otherwise
  `{` starts on its own line. Prefer readable lines up to about 240 columns.
- Modify handwritten source first. Do not hand-edit generated schema C/JSON/PHP files
  or coverage HTML; regenerate them when their inputs change.
- When a schema or wire rule changes, verify its boundary bytes independently in each
  affected codec. Keep one FIXME topic per reviewable change as previously requested.

## Open items / checks worth doing next

1. Check whether `tsch_iter_write_end(..., NULL)` remains useful and audit private
   legacy naming only if touching those APIs; neither is part of the current task.
2. Re-run C coverage after future C source changes; inspect the existing
   executable-stack linker warning from test code and any stale gcov profiles.
3. Consider making C/PHP test harnesses return nonzero on internal failure so CI
   cannot mistake a printed failure for success.
4. Keep cross-language edge-case tests aligned whenever schema types or Simple-TLV
   conversion rules change. Reconcile this handoff after such changes rather than
   relying on its snapshot counts or HEAD.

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
