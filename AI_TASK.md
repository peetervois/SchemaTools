# Fixed-width integer codec task

## Goal

Reintroduce explicit signed and unsigned integer widths into the schema language and
implement the same range handling, diagnostics, and validation behavior in the C,
PHP, JavaScript, and Python 3 codecs.

The Simple-TLV binary format does not change. Integer width is a schema constraint;
the wire value continues to use the existing variable-length integer encoding.

## Motivation

Small devices need explicit storage limits such as `UINT8`, while PHP, JavaScript, and
Python normally expose wider or dynamically sized integers. Schemas also evolve: a
server field may change from `UINT8` to `UINT16` while deployed devices still read it
into `uint8_t`. Codecs must therefore enforce schema and destination boundaries,
preserve useful values through clamping when policy permits, and provide precise
diagnostics for application and protocol testing.

## Schema types and generated outputs

- Add `UINT8`, `UINT16`, `UINT32`, `UINT64`.
- Add `SINT8`, `SINT16`, `SINT32`, `SINT64`.
- Remove the language-defined `UINT`, `SINT`, and `FLOAT` types.
- `UINT`, `SINT`, and `FLOAT` remain legal user-defined schema names. For example,
  `UINT : UINT16` is an ordinary user alias and must receive no special migration
  handling from `schemacheck.py`.
- No backward-compatibility or migration aliases are required today.
- Use this flat-tree type order, shifting all later existing codes:

  1. `FLAG`
  2. `BOOL`
  3. `UINT8`
  4. `UINT16`
  5. `UINT32`
  6. `UINT64`
  7. `SINT8`
  8. `SINT16`
  9. `SINT32`
  10. `SINT64`
  11. `FLOAT32`
  12. `FLOAT64`
  13. `UTF8`
  14. `BLOB`
  15. `COLLECTION`
  16. `VARIADIC`

  `NONE` remains the zero/internal type before this list.
- Regenerate all committed C, PHP, JavaScript, and Python schema outputs. Existing
  generated-name collision handling in `schemacheck.py` must handle names such as a
  user-defined `UINT`; do not add a special case for the removed built-in type.
- `schemacheck.py` remains independent of binary codecs. Binary-message validation is
  implemented in each language codec, not added to the schema-checker command line.

## Common conversion rules

- Schema-aware reads in every language always calculate and write the clamped value
  when the wire value exceeds the schema or caller destination range. The selected
  policy callback determines the read return status: the permissive default does not
  veto, while the strict default vetoes and therefore returns failure.
- Schema-aware writes clamp to the schema range when policy permits.
- A negative signed value converted to an unsigned type clamps to zero.
- An unsigned value converted to a signed type never wraps negative; it clamps to the
  signed maximum.
- Float-to-integer conversion may discard the fractional part.
- Nonzero numeric values convert to `BOOL` true; zero converts to false.
- An absent explicitly requested item normally returns failure and leaves the
  destination unchanged. An absent schema `FLAG` is the exception: its read succeeds
  and writes `false`; a present `FLAG` succeeds and writes `true`. Absence of `BOOL`
  and other value types retains the generic failure/unchanged-destination behavior.
- An encoded zero `TV` is a valid false `BOOL`.
- Writing `FLAG` false omits the item, reports the event through the error callback,
  and succeeds unless the callback vetoes it.
- Preserve the existing FLOAT32/FLOAT64 evolution, rounding, NaN, and infinity rules.

## Effective range and reporting

- Decode into the widest suitable temporary before schema-aware conversion so the
  original wire value remains available for diagnostics.
- The effective allowed range is the intersection of the schema range and caller
  destination range.
- Report only the most restrictive active boundary. If schema and destination limits
  are equal, report the schema limit for deterministic behavior.
- Do not emit `SOURCE_TYPE_WIDER` when an actual clamp is reported. The clamp reason is
  the more useful diagnostic.
- In C, report `SOURCE_TYPE_WIDER` when a fixed-width source argument is wider than the
  schema type even if its current value fits. This helps find stale generated schemas
  and application declarations before a value actually overflows.
- PHP, JavaScript, and Python do not report `SOURCE_TYPE_WIDER`, because their ordinary
  integer types do not expose the corresponding binary storage width.

## C raw iterator status

The raw iterator remains schema- and strictness-free. It only knows the wire item and
the C destination supplied by the caller.

- Add accumulating public status bits with `OK == 0` and conditions for:
  `MISSING`, `CLAMP_MIN`, `CLAMP_MAX`, and `MALFORMED`.
- Successful operations do not clear existing status bits.
- Add `tsch_iter_t *tsch_iter_reset_status(tsch_iter_t *iter)`. It clears only the
  accumulated status and leaves iterator position and decoded-item state unchanged.
- A raw integer read that exceeds its C destination clamps and writes the destination,
  sets `CLAMP_MIN` or `CLAMP_MAX`, but returns `false`. The status tells the
  caller that the written clamped value is usable.
- A missing or malformed read returns failure, sets the corresponding status bit, and
  leaves the destination unchanged.
- The flaterator is responsible for resetting/interpreting iterator status when it
  uses the raw iterator. Direct iterator users manage status themselves.
- Do not add strict/permissive state to `tsch_iter_t` or its initializers.

## Current C iteration and value-I/O invariants to preserve

- `tsch_flater_next()` returns `bool`: `true` means it advanced to an accepted,
  schema-described item. It returns `false` at the current scope's TE, when no later
  accepted item exists, for an invalid call, or when traversal cannot continue safely.
- When a callback vetoes an item whose next boundary is safe, `tsch_flater_next()`
  skips that item and continues searching within the same call. Schema-unknown and
  recoverably malformed items are likewise skipped. A veto must not prematurely end a
  normal `while( tsch_flater_next( &flat ) )` validation traversal.
- All C raw-iterator and flaterator value-reading operations return `bool`. `true`
  means the value was read and accepted by current policy; `false` means missing,
  malformed, incompatible, or vetoed. Future clamped reads may write the clamped
  destination while returning `false`, as described by the status and callback rules.
- For BLOB reads, `blob->len` is destination capacity on entry and decoded length on
  success. An empty BLOB therefore returns `true` with length zero. On failure both the
  BLOB buffer and `blob->len` remain unchanged. Code that only needs the encoded value
  length calls `tsch_iter_vlen()` explicitly.
- All C raw-iterator value-writing operations return `bool`: `true` means the requested
  write succeeded and `false` means it failed. Convert the remaining flaterator value
  writers from historical byte-count returns to the same boolean contract. Iterators
  now own their positions, so callers no longer need a returned byte count for index
  advancement.
- Successful writing of an empty `BLOB` returns `true`. Successful omission of a false
  schema `FLAG` also returns `true`; callback veto returns `false`. Scope-writing APIs
  already return `bool` and retain that contract.
- Output writing is append-only. Output initialization and each successful value or
  scope write leave the flaterator decoded at the current scope's TE and ready for the
  next write. Failure rolls back the item and preserves the caller's position.
- `tsch_flater_write_scope()` keeps its supplied flaterator as the stable parent/root
  while the callback runs. It uses one temporary for the opened parent scope item and
  another temporary for the entered child passed to the writer. On failure only the
  original TE byte needs restoration; on success the completed parent temporary is
  copied back to the supplied flaterator.
- Once root diagnostics are added, a successful scope copy-back must preserve any
  sticky `root->has_errors` value set while the callback ran. Failure must leave that
  root flag set even though the binary item is rolled back.

## Flaterator policy and error state

- Do not store a strict/permissive boolean or enum in `tsch_flater_t`. Strictness is a
  callback policy, not iterator/flaterator state.
- Add only an `error_cb` argument to `tsch_flater_init_input()` and
  `tsch_flater_init_output()`. `NULL` selects the permissive default callback.
- Provide public permissive and strict default callbacks. Applications select the
  desired built-in policy by passing one of them, or provide a custom policy callback.
- Add a sticky, clearly named `has_errors` boolean to `tsch_flater_t`. It records that
  schema/message issues were observed without implying that the iterator is internally
  unusable. Its ultimate meaning is application policy: the application may handle the
  message, reject it, or use additional callback-owned state.
- Add a `tsch_flater_t *root` pointer. Root initialization sets `flat->root = flat` and
  clears `flat->has_errors`. Every child scope and positioned working copy inherits the
  same pointer through the existing structure copy. Every diagnostic directly sets
  `flat->root->has_errors = true`, giving immediate message-wide propagation without a
  parent pointer, explicit scope-exit operation, or propagation conditionals.
- `has_errors` is meaningful on the root flaterator; child copies access it through
  `root`. The callback receives the current scoped flaterator and may inspect its root.
- After initialization, the root flaterator must remain at the same memory address.
  Scoped and navigation copies are allowed and intentionally retain the original root
  pointer, but moving/copying the initialized root as a replacement root would leave a
  stale self-reference and is unsupported.
- `tsch_flater_reset()` does not clear `root->has_errors`; errors are sticky for the
  message. Initialization clears the flag. Add an explicit
  `tsch_flater_reset_errors()` operation for applications that intentionally begin a
  new diagnostic period without reinitializing the flaterator.
- PHP, JavaScript, and Python may expose a user-friendly strict/permissive option, but
  internally it only selects the corresponding default callback. Their default remains
  permissive.

### Callback policy

- A callback return of `false` means report without veto; `true` requests veto. Codec
  operations obey the callback result except where wire safety requires stopping or a
  traversal rule explicitly requires continuing.
- Every callback invocation sets `has_errors`, independently of its return value. This
  is a soft diagnostic state unless the operation or application policy makes it
  fatal. `COLLECTION_TAG_CHECK` is the one exception: it is a policy probe rather than
  a confirmed error, so it sets `has_errors` only when the callback confirms/vetoes a
  duplicate.
- Reads always produce the clamped destination. Callback `false` returns success;
  callback `true` returns failure so the application knows not to trust the substituted
  value.
- Writes always calculate the clamped value. Callback `false` writes it; callback
  `true` rolls the item back and returns failure.
- `SOURCE_TYPE_WIDER` and `FLAG_FALSE_OMITTED` follow the same callback rule. A vetoed
  false flag remains omitted and returns failure.
- A veto affects only the current scalar item. Applications may communicate a request
  to reject an entire message by their own state, for example a global or context
  variable set by the callback.

### Default policy table

| Condition | Permissive callback | Strict callback | May traversal continue? |
| --- | --- | --- | --- |
| Absent schema `FLAG` | Return success and write `false` | Same | Yes |
| Missing other requested item | Return failure; destination unchanged | Same | Yes |
| Read requires clamping | Return false: clamp and succeed | Return true: clamp and return failure | Yes |
| Write requires clamping | Return false: write the clamp | Return true: roll back and fail | Yes |
| Schema-unknown item | Return false: skip and continue | Return false: skip and continue | Yes |
| `COLLECTION_TAG_CHECK` | Return false without rescanning | Rescan the current scope; return true only for a confirmed duplicate | Yes, when the next boundary is safe |
| Recoverable malformed item | Return false; report and skip | Return false; report and skip | Yes |
| Unsafe wire structure | Invoke callback and stop | Invoke callback and stop | No |
| `SOURCE_TYPE_WIDER` | Return false: report only | Return true: veto | Yes |
| `FLAG_FALSE_OMITTED` | Return false: omit successfully | Return true: omit and return failure | Yes |

### Traversal, malformed input, and collection duplicates

- Every `error_cb` invocation sets the working flaterator's
  `root->has_errors` flag. A fully correct application/message interaction causes no
  callback invocations; informational misuse such as writing false to a `FLAG` is
  therefore also recorded.
- Recoverable malformed items whose next boundary is known invoke `error_cb`, are
  skipped within the same `tsch_flater_next()` call, and traversal continues in both
  modes so validation can report additional issues. A callback veto does not change
  this safe-continuation rule. If the next boundary cannot be determined safely,
  invoke the callback and stop traversal in both modes; guessing alignment is
  forbidden.
- Schema-unknown items invoke `error_cb`. Both defaults return false, but a custom
  callback may veto them—for example, output checking may delegate to strict policy and
  additionally veto unknown items.
- `VARIADIC` scopes never perform uniqueness checking; repeated tags are intentional.
- Each `COLLECTION` flaterator tracks the largest tag seen. A larger tag is known to be
  new and updates the value in O(1). For an equal or smaller tag, invoke the special
  `COLLECTION_TAG_CHECK` policy probe. The permissive callback immediately returns
  false. The strict callback confirms equality directly or, for a smaller tag, runs a
  dedicated raw-iterator search from the beginning of the current scope to the current
  item. The raw iterator jumps over subscopes and never invokes `error_cb`; no
  flaterator is cloned. Unique out-of-order tags remain valid. Strict checking is O(n)
  for increasing tag order and may be O(n^2) for unordered collections, with constant
  memory.
- `COLLECTION_TAG_CHECK` does not set `has_errors` merely by being invoked. Returning
  true confirms/vetoes a duplicate and sets the root error flag; false means no
  duplicate under the selected policy. Traversal continues whenever the next boundary
  is safe so validation can report further issues.

## Error callback

### C API

Use a callback type equivalent to:

```c
typedef bool (*tsch_flater_error_cb_t)(
    tsch_flater_t *flat,
    tsch_flater_error_reason_t reason,
    ... );
```

- Add only an `error_cb` argument to both flaterator initializers. Replace `NULL` with
  `tsch_flater_permissive_error_cb()` during initialization so normal codec paths do not
  repeatedly test the pointer for null.
- Provide `tsch_flater_permissive_error_cb()` and
  `tsch_flater_strict_error_cb()` as public, silent C policies implementing the table
  above.
- Custom callbacks define their own policy. Header and README documentation should
  recommend delegating first to one of the provided callbacks and then applying
  application-specific checks. For example, an output validator may delegate to the
  strict callback and additionally veto schema-unknown items.
- Because the callback API is variadic, also provide `va_list` policy helpers (for
  example `tsch_flater_permissive_error_vcb()` and
  `tsch_flater_strict_error_vcb()`) so a custom variadic callback can safely forward
  the original arguments. A callback that needs to inspect the arguments after
  delegation must use `va_copy` as required by C.
- Pass the scoped working flaterator used by the operation. Do not create another copy
  solely for the callback. It exposes the affected tag, name, flat row, schema type,
  and iterator state. Callback changes affect that working flaterator.
- FLOAT32 callback values are passed as `double`, following C variadic promotion;
  FLOAT64 values are also passed as `double`.
- Range and source diagnostics use a uniform variadic layout:

  ```c
  error_cb( flat, reason, peer_type, original_value );
  ```

  `peer_type` is the caller destination type while reading and the source argument type
  while writing. Pass `original_value` as `uint64_t`, `int64_t`, or `double`, selected
  from the operation and peer type. The callback reason documents the exact argument
  types required by `va_arg`.

### Other languages

- PHP, JavaScript, and Python expose an optional error callback with matching reason
  names and native values.
- Their permissive and strict default callbacks log a descriptive message using the
  language's conventional error facility and apply the same policy table as C. A
  custom callback should be able to delegate to either provided policy before adding
  application-specific checks.
- Exceptions thrown by application callbacks propagate unchanged. An application that
  wants ordinary accept/veto behavior must catch exceptions inside its callback and
  return a boolean.

### Agreed reason categories

- schema lower-bound clamp;
- schema upper-bound clamp;
- destination lower-bound clamp;
- destination upper-bound clamp;
- C source type wider than the schema type;
- false `FLAG` omitted;
- malformed item;
- schema-unknown item in either mode;
- special `COLLECTION_TAG_CHECK` policy probe; a true result means a confirmed
  duplicate.

Use generic reasons rather than embedding every integer width in the enumerator name;
the callback reads the schema type from the flaterator and receives `peer_type`.

## Tests required

- Cover every fixed-width signed and unsigned type.
- For both reads and writes, test values below minimum, at minimum, in range, at
  maximum, and above maximum where a wider source/wire representation exists.
- Test signed-to-unsigned negative clamping and unsigned-to-signed upper clamping.
- Test schema-bound versus destination-bound reasons, including equal-bound schema
  precedence and cases where only the most restrictive limit is reported.
- Test permissive and strict default callback results for every reason.
- Test that custom callback return controls clamped read/write status and rollback.
- Test schema-unknown items with both defaults, plus a custom strict-derived output
  policy that vetoes them.
- Test strict-default clamp veto, clamped read destination values accompanied by
  failure status, and complete write rollback.
- Test `SOURCE_TYPE_WIDER` with fitting and overflowing C values.
- Test false `FLAG` omission, callback acceptance/veto, and successful omission.
- Test boolean write results for successful scalar writes, empty `BLOB`, accepted false
  `FLAG` omission, callback veto, insufficient buffer space, and scope rollback. No C
  writer may expose or require a byte-count return.
- Test boolean raw-iterator and flaterator read results for scalars, empty and nonempty
  BLOBs, missing or malformed values, conversion failure, and future callback veto.
  Confirm successful BLOB reads publish the decoded length and failed reads preserve
  both the original capacity and destination buffer.
- Test raw iterator `MISSING`, `CLAMP_MIN`, `CLAMP_MAX`, and `MALFORMED` accumulation,
  clamped destination writes with failure returns, and `tsch_iter_reset_status()`.
- Test absent/present `FLAG` reads and confirm absent `BOOL` remains missing.
- Test immediate `has_errors` propagation through `flat->root` from nested scopes and
  positioned working copies.
- Test that `tsch_flater_reset()` preserves the root error flag, initialization clears
  it, and `tsch_flater_reset_errors()` explicitly clears it.
- Test that root initialization creates the self-reference and child/navigation copies
  retain it.
- Test recoverable malformed traversal versus mandatory stop when the next boundary is
  unsafe. Confirm that a safely vetoed item is skipped within the same
  `tsch_flater_next()` call and that iteration can still reach later valid items.
- Test that `tsch_flater_write_scope()` passes a temporary child rather than the root
  object to its writer, preserves the caller on rollback, and retains root diagnostics
  across both rollback and successful parent-state copy-back.
- Test increasing, duplicate, and unique out-of-order collection tags. Confirm the
  permissive callback never rescans, the strict callback avoids rescanning increasing
  tags, `COLLECTION_TAG_CHECK` sets errors only for confirmed duplicates, its raw scan
  jumps over subscopes without callbacks, and variadics never perform uniqueness
  checks.
- Test custom C callback delegation through the `va_list` helpers, including the
  required `va_copy` path when the custom callback also examines arguments.
- Regenerate schemas and run the complete C, PHP, JavaScript, and Python test suites.
- Keep literal reviewable hexadecimal reference messages and verify cross-language
  encoded bytes remain identical.

## Explicitly excluded diagnostics

- Do not add `SOURCE_TYPE_MISMATCH`. Safe conversions such as reading into a wider type
  do not need a mismatch callback.
- The raw iterator status set is complete with `MISSING`, `CLAMP_MIN`, `CLAMP_MAX`, and
  `MALFORMED`.
