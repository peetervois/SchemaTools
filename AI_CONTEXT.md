# Session handoff

## Goal

Bring SchemaTools and the C codec/checker in line with the new lean `simple_tlv`
encoding while keeping the schema itself encoding-independent. The current focus is an
append-only C writer and scope-local iterators: the codec iterates raw TLV items, while
the flaterator exposes only items described by the schema flat tree.

## Current state and findings

- Project: `/home/peeter/Projektid/Tauria/SchemaTools`, branch `simple_tlv`.
- Working tree was clean when this file was created; HEAD was `a5a7b41`.
- The recorded C test report shows 112 tests and 0 failures.
- Simple-TLV forms are encoded in the low two bits: `TF=0`, `TV=1`, `TLV=2`,
  `TC=3`; zero (`tag=0`, `TF`) is `TE`.
- `TC` has no length. Nested scopes end at `TE`; root message framing is the
  application's responsibility and may instead use `blob.len`.
- The schema can describe structures used with multiple binary encodings, JSON, and
  Python data; simple-TLV is one implementation, not part of the schema abstraction.

## Relevant code

- `codecs/bin_c/src/tschema_codec.h`: `tsch_blob_t`, `tsch_iter_t`,
  `TSCH_ITER_INIT`, iterator/read/write API.
- `codecs/bin_c/src/tschema_codec.c`: `tsch_iter_next()`,
  `tsch_iter_enter_scope()`, `tsch_iter_append()`, `tsch_iter_write_scope()`, and
  `tsch_iter_write_end()`.
- `codecs/bin_c/src/tschema_check.h/.c`: `tsch_flater_t`, flat-tree decoding,
  schema-aware reads/writes, scope callbacks, and rollback.
- `schemacheck.py`: schema blob/C output generation updated to use blob structures.
- `codecs/bin_c/README.md` and `codecs/bin_c/test/README.md`: current iterator,
  append, TE, and flaterator behavior.
- `codecs/bin_c/test/test_buf.c` and `test_flater.c`: simple-TLV, independent nested
  scopes, reset, malformed input, wide integers, append failure, and rollback tests.

## Decisions made

- Writes only append at the current automatic `TE`; overwriting and stuffing were
  removed.
- A failed write must leave both buffer and iterator unchanged.
- `tsch_iter_t` contains only the scope-relative `blob` and decoded item state
  (`idx`, `next`, `val`, `tag`, `vlen`, `lc`). It has no persistent scope counter and
  no saved root/message blob.
- Entering a `TC` creates a separate iterator whose buffer begins at the collection
  contents, length is the remaining capacity, and indexes begin at zero. Resetting it
  therefore returns to the beginning of that scope.
- `tsch_iter_next()` uses only a temporary nesting depth to skip complete nested `TC`
  items. It stops at the current scope's `TE`.
- Iterator validity requires `idx < blob.len`; `next == blob.len` may describe a
  boundary, but scope entry additionally requires `parent->next < parent->blob.len`
  so the first child or automatic `TE` is readable/writable.
- Appending replaces the current automatic `TE` and supplies the next one.
  `tsch_iter_write_end()` supplies the enclosing scope's automatic `TE`.

## Changes already made

- Renamed public `tausch_*`/`TAUSCH_*`/`tauschema_*` names to
  `tsch_*`/`TSCH_*`/`tschema_*` and corrected renamed include directives.
- Updated Markdown terminology from old tag/length concepts to ITEM forms and the
  revised VLUINT/simple-TLV description.
- Updated codec decoding/writing for TF, TV, TLV, TC, and TE, including 64-bit TV
  values, flags, booleans, signed values, blobs/UTF-8, floats, and malformed input.
- Removed stuffing and overwrite APIs/behavior from C sources, headers, and docs.
- Converted writer buffer handling to `tsch_blob_t` and retained rollback on failure.
- Adapted flaterator navigation and writes to independent scope iterators.
- Added/updated tests and coverage output for the new behavior.

## Unresolved issues and assumptions to verify

- `tsch_iter_append()` still has a FIXME on the unlikely encode-failure path after a
  preflight size check: confirm that partial bytes and the original `TE` are always
  restored for every `tsch_size_t` configuration.
- Re-audit `tsch_flater_write_scope()` rollback. It currently finds root ends and uses
  `memmove`; verify it for multiple nesting levels and all callback failure points under
  scope-relative blobs.
- Confirm callers correctly distinguish a root ending at `blob.len` from a nested scope,
  which must have `TE`.
- Verify builds with the intended Fedora 42 compiler settings and each supported
  `tsch_size_t`, especially boundary/overflow cases.
- Some legacy internal identifiers/comments remain (for example
  `v_tausch_flater_go_to`, `v_tausch_flater_rd_donotuse`, and the old check-header
  guard). Decide whether these are intentionally private compatibility remnants or
  should complete the rename.
- Generated coverage files are tracked. Avoid treating them as hand-edited source and
  decide separately whether future test runs should update them.

## Recommended next steps

1. Add focused failure-injection tests for `tsch_iter_append()` and nested flaterator
   callback rollback, then resolve the append FIXME.
2. Run the full C test/coverage target with Fedora 42 system headers and test supported
   `tsch_size_t` widths; inspect warnings as well as failures.
3. Audit remaining legacy `tausch`/`tauschema` identifiers and documentation wording,
   changing only intentional non-generated files.
4. Review root-boundary and nested-`TE` API documentation against actual application
   usage before further simplifying the iterator/automater interface.
   
## When we want to update this file, then follow the following instruction

Create a concise handoff summary of the current session in
AI_CONTEXT.md in the current project.

Include:
- what we are trying to accomplish
- important findings
- relevant files, functions and data structures
- decisions already made
- changes already made
- unresolved issues
- assumptions that still need verification
- recommended next steps

Do not modify any other files during this handoff creation.



