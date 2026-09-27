---
name: schematools-codec-integration
description: Integrate a SchemaTools schema and its generated flat tree with an application codec in C, PHP, JavaScript, or Python 3. Use when implementing or testing message encoding and decoding in a consuming project, not changing the wire format itself.
---

# Integrate a SchemaTools codec

Locate the SchemaTools checkout and read its `README.md`, `codecs/README.md`, and the README for the selected language. Use the checked-out version's commands and APIs; do not assume another version's generated tree is compatible. Keep the application schema as the source of truth and regenerate outputs with `schemacheck.py` rather than hand-editing them.

1. Establish the exact application message shape and language, the generated-schema format it needs, transport framing, and whether raw TLV or schema-aware validation is required. Schema structure and Simple-TLV wire encoding are separate concerns.
2. Generate the required C, PHP, or JSON flat tree from the intended schema version. Wire up encode/decode using the language codec's documented native collection, variadic, sequence, `FLAG`, `BOOL`, numeric, UTF8, and BLOB representations. Do not assume these shapes are interchangeable across languages.
3. Define the application's handling of absent fields, unknown well-formed tags, duplicate `COLLECTION` tags, malformed wire input, and numeric clamping. Use the codec's documented callback or status behavior rather than assuming strict and permissive policies are identical. Enable trusted TL skipping only for input already validated or otherwise trusted.
4. Add representative tests with literal, reviewable hexadecimal message bytes: check both encoding against expected bytes and decoding those bytes, including nested scopes and any relevant boundaries. Test failure paths that matter to the application. Run the selected language's tests and inspect internal failure counts if its harness can return success despite failed checks.

Report the schema version/artifact used, wire fixtures, policy decisions, test results, and unresolved interoperability limits. If the task requires changing schema-language or Simple-TLV rules, stop and scope that as a SchemaTools maintenance change instead of silently changing the application integration.
