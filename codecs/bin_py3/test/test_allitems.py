#!/usr/bin/env python3
import json
import math
import pathlib
import random
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parents[1] / "src"))
from codec import decode, encode


def blob(hex_text):
    return bytes.fromhex(hex_text)


schema = json.loads((pathlib.Path(__file__).parent / "tschema_allitems_schema.json").read_text())
message = [
    "test_flag", {"test_bool": False}, {"test_uint": 34567}, {"test_sint": -34567},
    {"test_float32": 12.345}, {"test_float64": 12.345678901234567}, {"test_utf8": "abcdöäõüøå"},
    {"test_blob": bytes.fromhex("123456789012345678901234567890")},
    {"test_uint16": 65535}, {"test_uint32": 4294967295}, {"test_uint8": 255},
    {"test_sint16": -32768}, {"test_sint32": -2147483648}, {"test_sint8": -128}, "test_flag",
]
message_hex = "a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 c11fffff03 c51fffffffff0f c91fff01 cd1f80807e d11f8080808078 d51f807f a01f 00"
assert encode(schema, message) == blob(message_hex)
decoded = decode(schema, blob(message_hex))
assert decoded[:4] == message[:4]
assert math.isclose(decoded[4]["test_float32"], 12.345, abs_tol=0.0005)
assert decoded[5:] == message[5:]

for name, minimum, hex_text in (
    ("test_sint16", -32768, "cd1f80807e 00"),
    ("test_sint32", -2147483648, "d11f8080808078 00"),
):
    minimum_message = [{name: minimum}]
    minimum_wire = blob(hex_text)
    assert encode(schema, minimum_message) == minimum_wire
    assert decode(schema, minimum_wire, strict=True) == minimum_message

sint_min = -(1 << 63)
sint_min_message = [{"test_sint": sint_min}]
sint_min_wire = blob("ad1f8080808080808080807f 00")
assert encode(schema, sint_min_message) == sint_min_wire
assert decode(schema, sint_min_wire, strict=True) == sint_min_message

# The same literal SINT64 payloads are tested in C, PHP, and JavaScript.
# Python retains the full int64 range, including values outside JavaScript's safe range.
sint64_cases = (
    (-281474976710655, "81808080808040"),
    (-281474976710656, "80808080808040"),
    (-281474976710657, "ffffffffffffbf7f"),
    (-9007199254740990, "8280808080808070"),
    (-9007199254740991, "8180808080808070"),
    (0, "00"),
    (281474976710655, "ffffffffffff3f"),
    (281474976710656, "808080808080c000"),
    (281474976710657, "818080808080c000"),
    (9007199254740990, "feffffffffffff0f"),
    (9007199254740991, "ffffffffffffff0f"),
    (-9007199254740992, "8080808080808070"),
    (-9007199254740993, "ffffffffffffff6f"),
    (9007199254740992, "8080808080808010"),
    (9007199254740993, "8180808080808010"),
    (-(1 << 63), "8080808080808080807f"),
    ((1 << 63) - 1, "ffffffffffffffffff00"),
)
for value, payload_hex in sint64_cases:
    native = [{"test_sint": value}]
    wire = blob("ad1f" + payload_hex + "00")
    assert encode(schema, native) == wire, f"{value} SINT64 encoding"
    assert decode(schema, wire, strict=True) == native, f"{value} SINT64 decoding"

# Sample both signs at each of the ten possible SINT64 payload lengths.
random_payload_lengths = range(1, 11)
for payload_len in random_payload_lengths:
    high_bit = 1 << (62 if payload_len == 10 else 7 * payload_len - 2)
    for sign in (-1, 1):
        magnitude = random.randint(high_bit, high_bit | (high_bit - 1))
        value = -magnitude - 1 if sign < 0 else magnitude
        native = [{"test_sint": value}]
        wire = encode(schema, native, strict=True)
        assert wire is not None and len(wire) == payload_len + 3, f"{value} random SINT64 encoded length"
        assert decode(schema, wire, strict=True) == native, f"{value} random SINT64 round trip, wire {wire.hex()}"

variadic = [{"test_variadic": ["a_flag", "a_flag", "a_flag"]}]
variadic_hex = "c302 a01f a01f a01f 00 00"
assert encode(schema, variadic) == blob(variadic_hex)
assert decode(schema, blob(variadic_hex)) == variadic

collection = [{"test_collection": {"a_flag": True, "a_bool": False, "a_sint": -456}}]
collection_hex = "2b a01f a51f00 ad1fb87c 00 00"
assert encode(schema, collection) == blob(collection_hex)
assert decode(schema, blob(collection_hex)) == collection

root_sequence = [{"test_root_sequence": [1, 2]}]
root_sequence_hex = "d91f01 d91f02 00"
assert encode(schema, root_sequence) == blob(root_sequence_hex)
assert decode(schema, blob(root_sequence_hex), strict=True) == root_sequence
assert encode(schema, [{"test_root_sequence": []}]) == b"\0"
assert decode(schema, b"\0") == []

sequence_collection_hex = "2b 5101 a51f00 5102 54 54 00 00"
sequence_collection = [{"test_collection": {"a_sequence": [1, 2], "a_bool": False, "a_flags": [True, True]}}]
assert decode(schema, blob(sequence_collection_hex), strict=True) == sequence_collection
assert encode(schema, sequence_collection) == blob("2b 5101 5102 a51f00 54 54 00 00")
assert decode(schema, blob("2b 5101 0100 5102 00 00"), strict=True) == [{"test_collection": {"a_sequence": [1, 2]}}]

sequence_variadic = [{"test_variadic": [{"a_sequence": [1, 2]}, {"a_bool": False}, {"a_sequence": [3]}]}]
sequence_variadic_hex = "c302 5101 5102 a51f00 5103 00 00"
assert encode(schema, sequence_variadic) == blob(sequence_variadic_hex)
assert decode(schema, blob(sequence_variadic_hex), strict=True) == sequence_variadic
adjacent_runs = [{"test_variadic": [{"a_sequence": [1, 2]}, {"a_sequence": [3]}]}]
adjacent_runs_hex = "c302 5101 5102 0100 5103 00 00"
assert encode(schema, adjacent_runs) == blob(adjacent_runs_hex)
assert decode(schema, blob(adjacent_runs_hex), strict=True) == adjacent_runs
unknown_delimiter_hex = "c302 5101 6500 5102 00 00"
assert decode(schema, blob(unknown_delimiter_hex), strict=True) == [{"test_variadic": [{"a_sequence": [1]}, {"a_sequence": [2]}]}]

complex_sequence = [{"test_collection_sequence": [{"a_sequence": [1]}, {"a_sequence": [2]}]}]
complex_sequence_hex = "df1f 5101 00 df1f 5102 00 00"
assert encode(schema, complex_sequence) == blob(complex_sequence_hex)
assert decode(schema, blob(complex_sequence_hex), strict=True) == complex_sequence
assert decode(schema, blob("df1f 5101 0100 5102 00 df1f 5103 00 00"), strict=True) == [
    {"test_collection_sequence": [{"a_sequence": [1, 2]}, {"a_sequence": [3]}]}
]

# Each declaration is a direct [name] : TYPE = tag; spaces delimit wire items,
# never bytes within one TF/TV/TLV item.
sequence_type_cases = [
    ("seq_flag", [True, True], "50 50 00"),
    ("seq_bool", [False, True], "5500 5501 00"),
    ("seq_uint8", [1, 2], "5901 5902 00"),
    ("seq_uint16", [1, 2], "5d01 5d02 00"),
    ("seq_uint32", [1, 2], "6101 6102 00"),
    ("seq_uint64", [1, 2], "6501 6502 00"),
    ("seq_sint8", [-1, 1], "697f 6901 00"),
    ("seq_sint16", [-1, 1], "6d7f 6d01 00"),
    ("seq_sint32", [-1, 1], "717f 7101 00"),
    ("seq_sint64", [-1, 1], "757f 7501 00"),
    ("seq_float32", [1.5, -2.0], "7a040000c03f 7a04000000c0 00"),
    ("seq_float64", [1.5, -2.0], "7e08000000000000f83f 7e0800000000000000c0 00"),
    ("seq_utf8", ["A", "é"], "82010141 820102c3a9 00"),
    ("seq_blob", [blob("00ff"), blob("01")], "86010200ff 86010101 00"),
    ("seq_blob", [b"", blob("ff")], "860100 860101ff 00"),
    ("seq_collection", [{"value": 1}, {"value": 2}], "8b01 0501 00 8b01 0502 00 00"),
    ("seq_variadic", [[{"value": 1}], [{"value": 2}]], "8f01 0501 00 8f01 0502 00 00"),
]
for name, values, expected_hex in sequence_type_cases:
    native = [{name: values}]
    assert encode(schema, native) == blob(expected_hex), name + " encode"
    assert decode(schema, blob(expected_hex), strict=True) == native, name + " decode"
complex_run_cases = [
    ("seq_collection", {"value": 1}, {"value": 2}, "8b01 0501 00 0100 8b01 0502 00 00"),
    ("seq_variadic", [{"value": 1}], [{"value": 2}], "8f01 0501 00 0100 8f01 0502 00 00"),
]
for name, first, second, expected_hex in complex_run_cases:
    native = [{name: [first]}, {name: [second]}]
    assert encode(schema, native) == blob(expected_hex), name + " TL-separated encode"
    assert decode(schema, blob(expected_hex), strict=True) == native, name + " TL-separated decode"

empty_blob = [{"test_blob": b""}]
empty_blob_hex = "ba1f00 00"
assert encode(schema, empty_blob) == blob(empty_blob_hex), "empty BLOB encode"
assert decode(schema, blob(empty_blob_hex), strict=True) == empty_blob, "empty BLOB decode"

nonfinite = [
    {"test_float32": math.nan}, {"test_float32": math.inf}, {"test_float32": -math.inf},
    {"test_float64": math.nan}, {"test_float64": math.inf}, {"test_float64": -math.inf},
]
nonfinite_hex = "b21f04ffff7f7f b21f04ffff7fff be1f08ffffffffffffef7f be1f08ffffffffffffefff 00"
assert encode(schema, nonfinite) == blob(nonfinite_hex)
expected_nonfinite = [
    {"test_float32": float.fromhex("0x1.fffffep+127")}, {"test_float32": -float.fromhex("0x1.fffffep+127")},
    {"test_float64": sys.float_info.max}, {"test_float64": -sys.float_info.max},
]
assert decode(schema, blob(nonfinite_hex)) == expected_nonfinite
wire_nonfinite_hex = "b21f040000c07f b21f040000807f b21f04000080ff be1f08000000000000f87f be1f08000000000000f07f be1f08000000000000f0ff 00"
assert decode(schema, blob(wire_nonfinite_hex)) == expected_nonfinite

evolved = [dict(row) for row in schema]
next(row for row in evolved if row["name"] == "test_float32")["type"] = "FLOAT64"
next(row for row in evolved if row["name"] == "test_float64")["type"] = "FLOAT32"
evolved_decoded = decode(evolved, blob(message_hex))
assert math.isclose(evolved_decoded[4]["test_float32"], 12.345, abs_tol=0.0005)
assert evolved_decoded[5]["test_float64"] == 12.345678901234567

policy_reasons = []
def accept_policy(reason, details):
    policy_reasons.append(reason)
    return False

assert encode(schema, [{"test_uint8": 300}], error_callback=accept_policy) == blob("c91fff01 00")
assert decode(schema, blob("c91fac02 00"), error_callback=accept_policy) == [{"test_uint8": 255}]
assert policy_reasons.count("SCHEMA_CLAMP_MAX") == 2
assert encode(schema, [{"test_uint8": 300}], strict=True) is None
assert decode(schema, blob("c91fac02 00"), strict=True) is None
assert encode(schema, [{"test_flag": False}], error_callback=accept_policy) == b"\0"
assert encode(schema, [{"test_flag": False}], strict=True) is None

check_count = 55 + 2 * len(sint64_cases) + 4 * len(random_payload_lengths) + 2 * len(sequence_type_cases) + 2 * len(complex_run_cases)
print(f"Python 3 allitems tests passed: {check_count}")
