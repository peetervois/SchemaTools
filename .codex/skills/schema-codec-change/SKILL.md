---
name: schema-codec-change
description: Apply a SchemaTools schema-language or Simple-TLV rule change across the affected codecs, generated schemas, tests, and documentation.
---

# Schema and codec changes

Use this skill when changing schema syntax, item/type semantics, Simple-TLV wire rules, or their cross-language message mapping. Do not invoke it for an isolated implementation fix that leaves those rules unchanged.

1. Check the worktree and the requested scope. Preserve existing staged and unstaged changes, keep each reviewable change to one topic, and do not commit unless asked. Read the relevant parts of `README.md`, `codecs/README.md`, the affected codec READMEs, and `AI_CONTEXT.md`; verify handoff claims against current code.
2. Identify the affected layers before editing: `schemacheck.py`, C iterator/tree iterator/flaterator, PHP iterator/flaterator and whole-message converters, JavaScript and Python codecs, generated flat trees, and format documentation. Change only layers actually affected by the rule. Keep previously assigned contextual tag numbers stable.
3. Work out the exact expected wire bytes and native message shape independently of an encoder. Preserve the distinctions between the encoding-independent schema and Simple-TLV, TL as a wire control and VARIADIC sequence boundary, and `[name]` as a concrete occurrence modifier. Trusted TL skipping must remain opt-in.
4. Edit handwritten source and documentation first. Regenerate affected C/PHP/JSON schema outputs with `schemacheck.py`; do not hand-edit generated files. Regenerate Doxygen only when its C API inputs change and the task warrants it.
5. Add or update focused tests in affected languages. Compare encoding with literal hexadecimal reference bytes and decode those bytes independently; include relevant scope, boundary, malformed-input, and `[sequence]`/TL cases. Respect JavaScript's safe-integer limit for 64-bit types.
6. Run the relevant codec and schema tests. The C and PHP test harnesses can exit with status zero even when they print failed checks: inspect their internal failure counts, not only the process status. `codecs/bin_c/test/testit.sh` deletes and recreates build outputs, so use it only when that clean rebuild is appropriate. Run coverage when requested or when it materially helps assess a C change.

Report the changed rule, affected layers, exact-byte evidence, tests, and any remaining limitations. Update `AI_CONTEXT.md` when the change materially alters the architecture or handoff, without treating its snapshot counts as authoritative.
