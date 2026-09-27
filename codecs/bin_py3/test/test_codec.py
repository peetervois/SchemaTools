#!/usr/bin/env python3
import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parents[1] / "src"))
from codec import INVALID_TL_HINT, decode, encode, encode_tl, patch_tl


def blob(hex_text):
    return bytes.fromhex(hex_text)


schema = json.loads((pathlib.Path(__file__).parent / "tschema_device_info_schema.json").read_text())
data = [{"info": {
    "msglen": 140,
    "name": "device",
    "slice": {"orig": 0, "data": b"abc"},
    "schbin": [{"schrow": {"idx": 1, "name": "info"}}],
}}]
expected = blob("03 05 8c 01 0a 06 64 65 76 69 63 65 23 09 00 06 03 61 62 63 00 27 07 1d 01 0a 04 69 6e 66 6f 00 00 00 00")

encoded = encode(schema, data)
assert encoded == expected
assert decode(schema, encoded) == data
assert decode(schema, encoded[:-1]) == data
assert decode(schema, bytes((0x4C, 0x00))) == []
assert decode(schema, bytes((0x02,))) is None
assert encode(schema, [{"info": {"name": "x", "bad": 1}}]) is None
assert encode(schema, [{"info": {"slice": {"data": [256]}}}]) is None
assert decode(schema, bytes((0x03, 0x05, 0x80, 0x00, 0x00))) == [{"info": {"msglen": 0}}]

assert decode(schema, b"\x01\x00" + expected) == data
tl_reasons = []
assert decode(schema, b"\x01\x01" + expected, error_callback=lambda reason, details: tl_reasons.append(reason) or False) == data
assert INVALID_TL_HINT in tl_reasons
assert encode_tl(300, 3) == bytes.fromhex("01 ac 82 00")
reserved_tl = bytearray(encode_tl(0, 3))
assert patch_tl(reserved_tl, 1, 3, 300)
assert reserved_tl == bytearray.fromhex("01 ac 82 00")

print("Python 3 codec tests passed: 13")
