#!/usr/bin/env python3
import json
import math
import pathlib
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

variadic = [{"test_variadic": ["a_flag", "a_flag", "a_flag"]}]
variadic_hex = "c302 a01f a01f a01f 00 00"
assert encode(schema, variadic) == blob(variadic_hex)
assert decode(schema, blob(variadic_hex)) == variadic

collection = [{"test_collection": {"a_flag": True, "a_bool": False, "a_sint": -456}}]
collection_hex = "2b a01f a51f00 ad1fb87c 00 00"
assert encode(schema, collection) == blob(collection_hex)
assert decode(schema, blob(collection_hex)) == collection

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

print("Python 3 allitems tests passed: 32")
