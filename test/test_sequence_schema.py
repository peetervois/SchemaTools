#!/usr/bin/env python3
"""Verify that [] is an occurrence modifier, not an inherited schema type."""

import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parents[1]))
from schemacheck import SchemaFactory


factory = SchemaFactory().set_schema_name("sequence")
assert factory.loadstring("""
[Point] : COLLECTION = 1
  x : UINT8 = 1
Point : END
origin : Point = 2
[path] : Point = 3
samples : COLLECTION = 4
  [values] : UINT8 = 1
  scalar : UINT8 = 2
samples : END
""") == 1

assert factory.root.subitems["Point"].sequence
assert not factory.root.subitems["origin"].sequence
assert factory.root.subitems["path"].sequence
assert factory.root.subitems["origin"].subitems is factory.root.subitems["path"].subitems
assert factory.pydict([{"origin": {"x": 1}}, {"path": [{"x": 2}, {"x": 3}]},
                       {"samples": {"values": [1, 2], "scalar": 7}}]) == 1
assert factory.pydict([{"samples": {"values": 4}}]) == -1

rows = factory.generate_flat_tree()
assert next(row for row in rows if row["name"] == "path")["sequence"]
assert not next(row for row in rows if row["name"] == "origin")["sequence"]
json_rows = json.loads(factory.produce_json_flattree(False))
assert next(row for row in json_rows if row["name"] == "path")["sequence"] is True
assert "sequence" not in next(row for row in json_rows if row["name"] == "origin")
factory.compile_flattlv("no-desc")
assert next(row for row in rows if row["name"] == "path")["_tlv"]["typ"] == (15 | 0x20)
assert next(row for row in rows if row["name"] == "origin")["_tlv"]["typ"] == 15
assert SchemaFactory().loadstring("[bad] : END") == 0

allitems = SchemaFactory()
assert allitems.loadfile(str(pathlib.Path(__file__).parent / "allitems.schema")) == 1
allitems_rows = allitems.generate_flat_tree()
allitems.compile_flattlv("no-desc")
for type_name in SchemaFactory.type_enum:
    if not type_name:
        continue
    name = "seq_" + type_name.lower()
    row = next(row for row in allitems_rows if row["name"] == name)
    assert row["type"] == type_name, name
    assert row["sequence"], name
    assert row["_tlv"]["typ"] == (SchemaFactory.type_enum[type_name] | 0x20), name
    if type_name in ("COLLECTION", "VARIADIC"):
        assert row["sub"] > 0, name

print("Schema sequence modifier tests passed")
