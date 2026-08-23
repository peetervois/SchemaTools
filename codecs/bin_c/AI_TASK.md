# C scope-writing and flat-tree iterator separation

## Goal

Simplify C scope writing and separate schema flat-tree navigation from binary
simple-TLV iteration.

`tsch_iter_t` must remain the low-level iterator over one binary scope.
`tsch_treeiter_t` must become the low-level iterator over one schema flat-tree
scope. `tsch_flater_t` must combine one `tsch_iter_t` and one
`tsch_treeiter_t`, adding schema checks while otherwise following the same
scope lifecycle as `tsch_iter_t`.

Do not retain the current special case where a flaterator with
`iter.blob.buf == NULL` is used as a schema-only iterator. Pure schema lookup
must use `tsch_treeiter_t` directly.

Implement and review this task in the stages below. Keep each stage focused so
it can be reviewed before continuing or committing.

## Important findings in the current code

- `tsch_iter_write_scope(parent, tag)` currently writes the TC item but requires
  a separate `tsch_iter_enter_scope(child, parent)` call.
- `tsch_flater_write_scope(flat, name, writer)` is currently the high-level,
  callback-based, transactional scope creator. Its name is needed for the new
  low-level manual scope-writing operation.
- `tsch_flater_t::scope` is not sufficient to return to a parent scope. It is
  used mainly to decode the owning scope row repeatedly and recover its `sub`
  index. Actual parent return already requires the caller to retain a separate
  parent flaterator.
- A scope can therefore store the index of its first schema child directly.
  This avoids repeated decoding of the owning scope row. The current scope type
  must also remain available because COLLECTION duplicate handling differs
  from VARIADIC handling.
- Schema-only behavior is currently selected by testing
  `flat->iter.blob.buf == NULL` in `tsch_flater_next()`,
  `tsch_flater_enter_scope()`, and `tsch_flater_go_to()`. Writing also creates
  temporary null-buffer flaterators in `tsch_flater_write_any()` and the current
  `tsch_flater_write_scope()`.
- The null-buffer convention mixes two independent state machines, complicates
  validation, and permits invalid flaterator states. Remove it rather than
  reproducing it in the new design.

## Decided API direction

### Binary iterator

Change the scope writer to create and enter the child atomically:

```c
bool tsch_iter_write_scope( tsch_iter_t *scope, tsch_iter_t *parent,
    tsch_size_t tag );
```

Contract:

- `parent` must be a valid output iterator positioned at the current scope's
  TE and ready for append.
- `scope` and `parent` must be distinct objects.
- On success, the TC header and its automatic TE are written, `parent` remains
  positioned on the TC item, and `scope` represents the TC contents.
- The empty child must be positioned at its decoded TE, immediately ready for
  `tsch_iter_write*()` calls. The caller must not need a separate
  `tsch_iter_enter_scope()` or `tsch_iter_next()` call.
- `tsch_iter_write_end(scope, parent)` closes the child, invalidates the child,
  and advances the parent to its new outer-scope TE as it does today.
- On failure, the binary buffer, parent, and supplied child storage remain
  unchanged. Implement through temporary iterator copies and commit the state
  only after append, child initialization, and TE positioning all succeed.
- Keep `tsch_iter_enter_scope()` for entering an existing input TC. It remains
  useful and retains its input/reset behavior.

Update all production and C test callers to use the combined operation.

### Flat-tree iterator

Introduce a public helper type in the schema-check layer, not in the raw codec
layer:

```c
typedef struct tsch_treeiter_s tsch_treeiter_t;
```

It should contain only schema navigation state. Recommended state is:

- the currently decoded `tsch_flatrow_t`;
- `idx`, the current row index (`TSCH_NOTHING` before the first row and `0` at
  the end/not found, preserving current conventions where practical);
- `first`, the index of the first row in this scope;
- the current scope kind, or an equivalently small value that distinguishes
  root/COLLECTION from VARIADIC for duplicate policy.

Do not store an owning/parent row index merely to recover `row.sub`. Entering a
child copies `parent.row.sub` into `child.first`. Returning to a parent is done
with the retained parent object, exactly like the binary iterator.

Add small, schema-only methods with clear failure and non-aliasing contracts:

```c
bool tsch_treeiter_init( tsch_treeiter_t *tree, tsch_schema_t *schema );
tsch_treeiter_t *tsch_treeiter_reset( tsch_treeiter_t *tree );
bool tsch_treeiter_next( tsch_treeiter_t *tree );
bool tsch_treeiter_enter_scope( tsch_treeiter_t *scope,
    const tsch_treeiter_t *parent );
bool tsch_treeiter_go_to_name( tsch_treeiter_t *tree, tsch_size_t name );
bool tsch_treeiter_go_to_tag( tsch_treeiter_t *tree, tsch_size_t tag );
```

The lookup methods search only the current scope, follow `row.next`, and skip
child scopes without entering them. Prefer searching with a temporary copy so
a failed lookup does not corrupt the caller's position. If multi-level
name-path lookup remains useful, implement it by composing current-scope lookup
and explicit tree scope entry; it must not require or inspect a binary buffer.

`tsch_treeiter_next()` and the lookup methods do no binary work, invoke no
flaterator callback, and allocate no dynamic or temporary collection storage.

### Flaterator structure and navigation

Refactor `tsch_flater_t` to contain:

```c
tsch_treeiter_t tree;
tsch_iter_t iter;
```

plus its existing callback/root/error and duplicate-tracking state. Remove the
separate `row`, `scope`, and `idx` fields after their users have moved to
`tree.row`, `tree.first`, and `tree.idx`.

Update accessors such as `tsch_flater_get()`, `tsch_flater_tag_n()`, tag text
lookup, error callbacks, tests, and internal conversions accordingly.

After this refactor:

- every valid flaterator has a real binary iterator with a non-NULL buffer;
- `tsch_flater_next()` advances both the binary iterator and schema tree
  iterator/search, while continuing to skip schema-unknown wire items and
  apply callback policy;
- `tsch_flater_enter_scope()` initializes both child iterators from the same
  parent scope item;
- pure schema traversal and lookup use `tsch_treeiter_t`, never a flaterator;
- remove every branch that gives `iter.blob.buf == NULL` schema-only meaning;
- normal API validation may still reject a genuinely NULL buffer.

Do not add implicit parent traversal to either iterator. A separate retained
parent object is the intended lean, resettable scope model.

### Flaterator write lifecycle

Rename the current callback-based function exactly as follows:

```c
bool tsch_flater_scope_creator( tsch_flater_t *flat, tsch_size_t name,
    tsch_flater_scope_writer_f writer );
```

Keep its transactional behavior: callback failure or close failure rolls the
complete new item back and restores the original flaterator. Update
`TSCH_FLATER_WRITE_SCOPE` to call `tsch_flater_scope_creator()` so existing
macro-based application syntax remains available.

Use the freed name for the new manual operation mirroring the raw iterator:

```c
bool tsch_flater_write_scope( tsch_flater_t *scope, tsch_flater_t *parent,
    tsch_size_t name );
bool tsch_flater_write_end( tsch_flater_t *scope, tsch_flater_t *parent );
```

`tsch_flater_write_scope()` must:

- require distinct child and parent storage;
- require the parent at its successful output end position;
- use `tsch_treeiter_t` lookup to find `name` in the current schema scope;
- require the schema row to be COLLECTION or VARIADIC with a child subtree;
- call the new atomic `tsch_iter_write_scope()`;
- initialize the child tree iterator at the beginning of `row.sub`;
- return a child flaterator positioned on its empty binary TE and ready for
  immediate flaterator writes;
- leave the parent on the new TC item until `tsch_flater_write_end()`;
- preserve callback, root error pointer, and scope-local duplicate state;
- leave child, parent, and binary unchanged on failure.

`tsch_flater_write_end()` must mirror `tsch_iter_write_end()`: verify the child
is successfully at its TE, close it through temporary copies, advance and reset
the parent flaterator to the outer scope's output TE, propagate root diagnostic
state, invalidate the child on success, and preserve both inputs on failure.
Callers must not need to access `scope.iter` directly to close a flaterator
scope.

Implement `tsch_flater_scope_creator()` on top of
`tsch_flater_write_scope()`, the writer callback, and
`tsch_flater_write_end()`. It alone supplies automatic rollback for a callback
body. Document that the manual open/write/close API does not automatically
abort an already opened scope if later application writes fail.

Refactor `tsch_flater_write_any()` and scope creation to perform their schema
lookups with a temporary `tsch_treeiter_t`. Do not null the binary buffer and do
not construct a schema-only flaterator.

## Implementation stages

1. Add `tsch_treeiter_t`, its unit tests, and schema-only lookup methods. Do not
   change public flaterator behavior in this stage.
2. Move flaterator schema state/navigation onto `tsch_treeiter_t`; remove the
   NULL-buffer mode and update navigation/read tests.
3. Change `tsch_iter_write_scope()` to atomically create the child; update raw
   iterator tests and all callers.
4. Rename the callback API, add manual `tsch_flater_write_scope()` and
   `tsch_flater_write_end()`, then update writer tests and macros.
5. Update C README/header examples, `AI_CONTEXT.md`, and generated Doxygen only
   after the APIs and tests are stable.

Stop after each stage for review unless explicitly instructed to continue.
Do not commit unless explicitly requested.

## Required tests

- Root and nested tree iteration, reset, end state, name lookup, tag lookup,
  empty subtree, failed lookup state preservation, and explicit child entry.
- Prove tree lookup works without constructing a `tsch_iter_t` or a
  `tsch_flater_t`.
- Raw scope open returns a child already on TE; immediate primitive write works.
- Nested raw scope writing preserves one TE byte per enclosing scope.
- Raw open failure at every tight buffer boundary changes neither bytes nor
  iterator objects.
- Raw close advances the parent and invalidates the child; close failure is
  non-destructive.
- Manual flaterator open/write/close for COLLECTION and VARIADIC, including
  nested scopes and continued writes in the parent.
- Schema-name missing, primitive used as scope, NULL arguments, aliased child
  and parent, reset/non-end parent, and insufficient buffer failures.
- Callback creator success and rollback continue to produce byte-identical
  messages to the existing tests.
- Input `tsch_flater_enter_scope()` remains resettable and continues to stop at
  the current scope TE.
- Strict/permissive callback behavior, duplicate handling, `root->has_errors`,
  and unknown-item skipping remain unchanged.
- No C source or test uses `iter.blob.buf = NULL` to request schema traversal.
- Run the complete C test suite and regenerate the C coverage report, scoped to
  `codecs/bin_c/src/`.
- Run `git diff --check`.

## Documentation and compatibility

- Update `codecs/bin_c/README.md`, public header Doxygen, examples, and function
  comments to distinguish binary iteration, schema-tree iteration, and their
  combination in a flaterator.
- Explicitly document parent/child ownership and positions before and after
  open and close.
- Update generated Doxygen after source documentation is correct; do not edit
  generated HTML manually.
- This is an intentional C API change. Update repository callers and tests; do
  not retain an ambiguous compatibility overload for the old lower-case
  `tsch_flater_write_scope()` callback signature.

## Acceptance criteria

- Scope writing at both abstraction levels is open-and-enter in one call.
- Iterator and flaterator manual scope APIs have matching lifecycle and
  argument order.
- The callback-based transactional helper has the name
  `tsch_flater_scope_creator()` and is built from the manual primitives.
- Flaterator contains and coordinates a binary iterator and a tree iterator.
- Schema lookup is independently usable and has no NULL-buffer convention.
- `tsch_flater_t::scope` is gone; the current schema scope begins from a stored
  first-child index and retains only the small additional scope-kind state
  needed by validation.
- All C tests pass, coverage is regenerated, documentation matches the final
  API, and no unrelated files are changed.
