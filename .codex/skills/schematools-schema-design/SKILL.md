---
name: schematools-schema-design
description: Design or revise an application SchemaTools .schema file, including scope structure, item types, reusable aliases, and native message shape. Use when defining an interface rather than changing the SchemaTools language or codec.
---

# Design an application schema

Use the SchemaTools checkout's `README.md` for schema syntax and semantics. Read `codecs/README.md` only when the chosen binary encoding matters; the schema language itself is not tied to Simple-TLV. If the checkout or authoritative project schema is unavailable, ask for it rather than inventing syntax.

1. Establish the interface boundary, existing schema versions, consumers, and example messages. Preserve already-published tag IDs in their wire scope. An omitted instance number can define a reusable alias; do not silently turn it into a transmitted member.
2. Select `COLLECTION` for a set of named members, `VARIADIC` for an ordered mixed stream, and `[name]` for a homogeneous 0..N member. Check their distinct JSON/Python/PHP shapes and Simple-TLV consequences in the current documentation. Treat nested scope and `$include` placement as part of the interface contract.
3. Choose explicit primitive widths and distinguish `FLAG` (presence) from `BOOL` (a value). Decide defaults and required fields at the application level; the schema declares items optional.
4. For every new transmitted member, follow the project's authoritative tag-allocation policy. If a draft uses `= ?`, resolve it through a separate allocation review before running the checker; verify current checker support before treating `?` as valid schema syntax. Do not reuse a retired ID or renumber published members just to make validation pass.
5. Validate the complete schema through `schemacheck.py`, including its includes, and test representative native structures and messages in each affected consumer. Keep literal binary fixtures only for encodings actually in use.

Report the schema choices, native shape, validation performed, and any unresolved compatibility or tag-ownership question. Do not edit generated schema outputs by hand.
