---
name: schematools-allocate-tag
description: Investigate and assign a stable SchemaTools tag ID to a new schema member, especially one marked "= ?", across includes, historical allocations, and owner-reserved ID ranges. Use for application interface allocation, not codec implementation.
---

# Allocate a SchemaTools tag

An ID is unique within its **wire scope**, not globally. `$include` merges definitions into the containing scope; a nested `COLLECTION` creates a different wire scope and is not a transparent allocation namespace. Read the current SchemaTools `README.md` and inspect `schemacheck.py` if syntax or validation behavior is uncertain.

1. Identify the exact new member, its containing wire scope, type, source file, and all inclusion contexts. Follow reused names/types and inherited IDs; distinguish a concrete transmitted member from an alias with no instance number. Search the full transitive include graph, not just the edited file.
2. Find the authoritative allocation source. A central interface repository may contain active and retired IDs, but current files or Git history alone may omit deployed versions. If ownership is partitioned into user-reserved ID ranges, determine the owner and range for this *scope* and inspect all included owners' reservations. Do not infer a range from the IDs currently used.
3. Choose an ID only from the requesting owner's permitted space, excluding active, reserved, and retired IDs. Verify type-specific restrictions on tag zero. Prefer a small valid ID when the wire encoding benefits, but never sacrifice stable ownership for compactness. Do not renumber existing published tags to accommodate a new member.
4. Explain the proposal with its full scope path, owner, ID, allocation source, include contexts, and why future independent changes to included schemas cannot claim it. Where no authoritative registry or enforced non-overlapping reservation exists, label the ID *provisional*; ask for an ownership decision before claiming future safety. A proposed new userspace policy needs agreement and checker/CI enforcement, not merely skill instructions.
5. If authorized to edit, replace the placeholder and update any existing allocation record in the same change. `= ?` is an authoring marker, not currently parsed by `schemacheck.py`; do not leave it in a schema expected to compile. Run the checker on the schema and relevant including schemas. Preserve unrelated staged and unstaged work.

Do not treat a wrapper `COLLECTION` as an invisible fix: it changes the binary message shape. Report any unexamined repository, unavailable history, or unenforced ownership rule as a limitation.
