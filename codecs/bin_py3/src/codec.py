"""Dependency-free Python 3 codec for the lean simple-TLV format."""

from __future__ import annotations

import math
import struct
import sys
from dataclasses import dataclass
from typing import Any, Dict, Iterable, List, Mapping, Optional, Sequence, Tuple


_SKIP = object()
_INVALID = object()
_FLOAT32_MAX = float.fromhex("0x1.fffffep+127")

SCHEMA_CLAMP_MIN = "SCHEMA_CLAMP_MIN"
SCHEMA_CLAMP_MAX = "SCHEMA_CLAMP_MAX"
DESTINATION_CLAMP_MIN = "DESTINATION_CLAMP_MIN"
DESTINATION_CLAMP_MAX = "DESTINATION_CLAMP_MAX"
SOURCE_TYPE_WIDER = "SOURCE_TYPE_WIDER"
FLAG_FALSE_OMITTED = "FLAG_FALSE_OMITTED"
MALFORMED_ITEM = "MALFORMED_ITEM"
SCHEMA_UNKNOWN_ITEM = "SCHEMA_UNKNOWN_ITEM"
UNSAFE_WIRE_STRUCTURE = "UNSAFE_WIRE_STRUCTURE"
COLLECTION_TAG_CHECK = "COLLECTION_TAG_CHECK"
INVALID_TL_HINT = "INVALID_TL_HINT"


def _warn(message: str) -> None:
    print(f"TschCodec: {message}", file=sys.stderr)


def _type_name(value: str) -> str:
    return value.upper() if isinstance(value, str) else ""


def permissive_error_callback(reason: str, details: Mapping[str, Any]) -> bool:
    _warn(f"{reason}: {details.get('message', '')}".rstrip())
    return False


def strict_error_callback(reason: str, details: Mapping[str, Any]) -> bool:
    permissive_error_callback(reason, details)
    return reason in {SCHEMA_CLAMP_MIN, SCHEMA_CLAMP_MAX, DESTINATION_CLAMP_MIN,
                      DESTINATION_CLAMP_MAX, SOURCE_TYPE_WIDER, FLAG_FALSE_OMITTED,
                      UNSAFE_WIRE_STRUCTURE, COLLECTION_TAG_CHECK, INVALID_TL_HINT}


def _integer_bounds(kind: str) -> Optional[Tuple[int, int, bool]]:
    if len(kind) < 5 or kind[:4] not in ("UINT", "SINT") or kind[4:] not in ("8", "16", "32", "64"):
        return None
    bits = int(kind[4:])
    if kind.startswith("UINT"):
        return 0, (1 << bits) - 1, False
    return -(1 << (bits - 1)), (1 << (bits - 1)) - 1, True


def _rows(schema: Any) -> Optional[Sequence[Mapping[str, Any]]]:
    if isinstance(schema, (list, tuple)):
        return schema
    if isinstance(schema, Mapping) and isinstance(schema.get("schema"), list):
        return schema["schema"]
    return None


@dataclass(frozen=True)
class _Item:
    tag: int
    lc: int
    payload: bytes = b""
    children: Optional[List["_Item"]] = None
    start: int = 0
    end: int = 0
    tl_valid: bool = True


class _Codec:
    def __init__(self, schema: Any, strict: bool = False, error_callback: Any = None):
        source = _rows(schema)
        if not source:
            raise ValueError("invalid schema")
        self.rows = list(source)
        for row in self.rows:
            if not isinstance(row, Mapping):
                raise ValueError("invalid schema row")
            if not isinstance(row.get("item"), int) or row["item"] < 0:
                raise ValueError("invalid schema item")
            if not isinstance(row.get("name"), str) or not isinstance(row.get("type"), str):
                raise ValueError("invalid schema row name or type")
            if not isinstance(row.get("sub"), int) or not isinstance(row.get("next"), int):
                raise ValueError("invalid schema links")
            if not isinstance(row.get("sequence", False), bool):
                raise ValueError("invalid sequence modifier")
            if row["item"] == 0 and (_type_name(row["type"]) in ("FLAG", "BOOL") or _integer_bounds(_type_name(row["type"])) is not None):
                raise ValueError("schema item 0 collides with TE or TL wire control")
        self.scopes: Dict[int, Dict[int, Mapping[str, Any]]] = {}
        for index, row in enumerate(self.rows):
            scope = 0 if index == 0 else row["sub"]
            if index != 0 and row["sub"] <= 0:
                continue
            start = row["sub"]
            members: Dict[int, Mapping[str, Any]] = {}
            seen = set()
            while start > 0:
                if start >= len(self.rows) or start in seen:
                    raise ValueError("invalid or cyclic schema links")
                seen.add(start)
                member = self.rows[start]
                if member["item"] in members:
                    raise ValueError("duplicate schema tag in scope")
                members[member["item"]] = member
                start = member["next"]
            self.scopes[scope] = members
        if 0 not in self.scopes:
            raise ValueError("schema has no root scope")
        self.has_errors = False
        self.error_callback = error_callback if callable(error_callback) else (strict_error_callback if strict else permissive_error_callback)

    def report(self, reason: str, details: Optional[Mapping[str, Any]] = None, probe: bool = False) -> bool:
        veto = bool(self.error_callback(reason, dict(details or {})))
        if not probe or veto:
            self.has_errors = True
        return veto

    def clamp_integer(self, row: Mapping[str, Any], value: Any) -> Any:
        bounds = _integer_bounds(_type_name(row["type"]))
        if bounds is None or not isinstance(value, (int, float)) or isinstance(value, bool) or (isinstance(value, float) and not math.isfinite(value)):
            return _INVALID
        original = value
        value = math.trunc(value)
        if value < bounds[0]:
            return _INVALID if self.report(SCHEMA_CLAMP_MIN, {"row": row, "original_value": original}) else bounds[0]
        if value > bounds[1]:
            return _INVALID if self.report(SCHEMA_CLAMP_MAX, {"row": row, "original_value": original}) else bounds[1]
        return value

    @staticmethod
    def read_vlu(data: bytes, pos: int = 0) -> Optional[Tuple[int, int]]:
        value = 0
        shift = 0
        while pos < len(data):
            byte = data[pos]
            pos += 1
            value |= (byte & 0x7F) << shift
            if not (byte & 0x80):
                return value, pos
            shift += 7
            if shift > 4096:
                return None
        return None

    @staticmethod
    def write_vlu(value: int) -> bytes:
        if not isinstance(value, int) or isinstance(value, bool) or value < 0:
            raise ValueError("VLUINT requires a non-negative integer")
        output = bytearray()
        while value >= 0x80:
            output.append((value & 0x7F) | 0x80)
            value >>= 7
        output.append(value)
        return bytes(output)

    @classmethod
    def read_sint(cls, payload: bytes) -> Optional[int]:
        if not payload:
            return None
        value = 0
        shift = 0
        for byte in payload:
            value |= (byte & 0x7F) << shift
            shift += 7
        if payload[-1] & 0x40:
            value -= 1 << shift
        return value

    @classmethod
    def write_sint(cls, value: int) -> bytes:
        if not isinstance(value, int) or isinstance(value, bool):
            raise ValueError("SINT requires an integer")
        output = bytearray()
        more = True
        while more:
            byte = value & 0x7F
            value >>= 7
            more = not ((value == 0 and not (byte & 0x40)) or (value == -1 and (byte & 0x40)))
            if more:
                byte |= 0x80
            output.append(byte)
        return bytes(output)

    @classmethod
    def parse_item(cls, data: bytes, pos: int) -> Optional[Tuple[_Item, int]]:
        item_start = pos
        header = cls.read_vlu(data, pos)
        if header is None:
            return None
        encoded, pos = header
        if encoded == 0:
            return _Item(0, 4, start=item_start, end=pos), pos
        tag, lc = encoded >> 2, encoded & 3
        if lc == 3:
            return _Item(tag, lc, children=[], start=item_start, end=pos), pos
        if lc == 0:
            return _Item(tag, lc, start=item_start, end=pos), pos
        if lc == 1:
            start = pos
            while pos < len(data):
                byte = data[pos]
                pos += 1
                if not (byte & 0x80):
                    break
            if pos == start or data[pos - 1] & 0x80:
                return None
            return _Item(tag, lc, data[start:pos], start=item_start, end=pos), pos
        length = cls.read_vlu(data, pos)
        if length is None:
            return None
        size, pos = length
        end = pos + size
        if end > len(data):
            return None
        return _Item(tag, lc, data[pos:end], start=item_start, end=end), end

    @classmethod
    def parse_scope(cls, data: bytes, pos: int, nested: bool) -> Optional[Tuple[List[_Item], int, bool]]:
        items: List[_Item] = []
        while pos < len(data):
            parsed = cls.parse_item(data, pos)
            if parsed is None:
                return None
            item, pos = parsed
            if item.lc == 4:
                return cls.validate_tl_items(items, item.start), pos, True
            if item.lc == 3:
                child = cls.parse_scope(data, pos, True)
                if child is None or not child[2]:
                    return None
                item = _Item(item.tag, item.lc, children=child[0], start=item.start, end=child[1])
                pos = child[1]
            items.append(item)
        return None if nested else (cls.validate_tl_items(items, pos), pos, False)

    @classmethod
    def validate_tl_items(cls, items: List[_Item], scope_end: int) -> List[_Item]:
        boundaries = {item.start for item in items}
        boundaries.add(scope_end)
        validated: List[_Item] = []
        for item in items:
            if item.tag == 0 and item.lc == 1:
                decoded = cls.read_vlu(item.payload)
                target = item.end + decoded[0] if decoded is not None and decoded[1] == len(item.payload) else -1
                item = _Item(item.tag, item.lc, item.payload, item.children, item.start, item.end, target >= item.end and target in boundaries)
            validated.append(item)
        return validated

    def primitive_decode(self, row: Mapping[str, Any], item: _Item) -> Any:
        kind = _type_name(row["type"])
        if kind == "FLAG":
            return True if item.lc == 0 else None
        integer = _integer_bounds(kind)
        if (kind == "BOOL" or integer is not None) and item.lc != 1:
            return None
        if kind in ("FLOAT32", "FLOAT64", "UTF8", "BLOB") and item.lc != 2:
            return None
        if kind == "BOOL":
            value = self.read_vlu(item.payload)
            return None if value is None or value[1] != len(item.payload) else bool(value[0])
        if integer is not None and not integer[2]:
            value = self.read_vlu(item.payload)
            return None if value is None or value[1] != len(item.payload) else self.clamp_integer(row, value[0])
        if integer is not None and integer[2]:
            value = self.read_sint(item.payload)
            return None if value is None else self.clamp_integer(row, value)
        if kind in ("FLOAT32", "FLOAT64"):
            if len(item.payload) not in (4, 8):
                return None
            value = struct.unpack("<f" if len(item.payload) == 4 else "<d", item.payload)[0]
            if math.isnan(value):
                return _SKIP
            if value == math.inf:
                return _FLOAT32_MAX if len(item.payload) == 4 else sys.float_info.max
            if value == -math.inf:
                return -_FLOAT32_MAX if len(item.payload) == 4 else -sys.float_info.max
            return value
        if kind == "UTF8":
            return item.payload.decode("utf-8", errors="replace")
        if kind == "BLOB":
            return bytes(item.payload)
        return None

    def decode_scope(self, scope: int, items: Iterable[_Item], variadic: bool) -> Optional[Any]:
        result: Any = [] if variadic else {}
        seen = set()
        members = self.scopes.get(scope, {})
        active_name = None
        for item in items:
            if item.tag == 0 and item.lc == 1:
                if not item.tl_valid:
                    self.report(INVALID_TL_HINT, {"item": item, "message": "TL does not end at a same-scope item boundary"})
                if variadic:
                    active_name = None
                continue
            row = members.get(item.tag)
            if row is None:
                self.report(SCHEMA_UNKNOWN_ITEM, {"item": item, "message": f"tag {item.tag}"})
                if variadic:
                    active_name = None
                continue
            sequence = row.get("sequence", False)
            if not variadic and not sequence and row["name"] in seen and self.report(COLLECTION_TAG_CHECK, {"row": row, "item": item}, True):
                continue
            seen.add(row["name"])
            value = self.decode_scope(row["sub"], item.children or [], _type_name(row["type"]) == "VARIADIC") if row["sub"] > 0 else self.primitive_decode(row, item)
            if value is _SKIP:
                continue
            if value is _INVALID:
                return None
            if value is None:
                return None
            if variadic:
                if sequence and active_name == row["name"]:
                    result[-1][row["name"]].append(value)
                elif sequence:
                    result.append({row["name"]: [value]})
                else:
                    result.append(row["name"] if _type_name(row["type"]) == "FLAG" else {row["name"]: value})
                active_name = row["name"] if sequence else None
            else:
                if sequence:
                    result.setdefault(row["name"], []).append(value)
                else:
                    result[row["name"]] = value
        return result

    def decode(self, binary: bytes) -> Optional[List[Any]]:
        if not isinstance(binary, (bytes, bytearray, memoryview)):
            return None
        parsed = self.parse_scope(bytes(binary), 0, False)
        if parsed is None:
            self.report(UNSAFE_WIRE_STRUCTURE, {"message": "malformed simple-TLV message"})
            return None
        return self.decode_scope(0, parsed[0], True)

    def primitive_encode(self, row: Mapping[str, Any], value: Any) -> Optional[Tuple[int, bytes]]:
        kind = _type_name(row["type"])
        if kind == "FLAG":
            if value is True:
                return 0, b""
            return _INVALID if self.report(FLAG_FALSE_OMITTED, {"row": row, "original_value": value}) else _SKIP
        if kind == "BOOL":
            return (1, self.write_vlu(1 if value else 0)) if isinstance(value, bool) else None
        integer = _integer_bounds(kind)
        if integer is not None:
            clamped = self.clamp_integer(row, value)
            if clamped is _INVALID:
                return _INVALID
            return 1, self.write_sint(clamped) if integer[2] else self.write_vlu(clamped)
        if kind in ("FLOAT32", "FLOAT64"):
            if not isinstance(value, (int, float)) or isinstance(value, bool):
                return None
            if math.isnan(value):
                return _SKIP
            limit = _FLOAT32_MAX if kind == "FLOAT32" else sys.float_info.max
            if value == math.inf or value > limit:
                value = limit
            elif value == -math.inf or value < -limit:
                value = -limit
            return 2, struct.pack("<f" if kind == "FLOAT32" else "<d", value)
        if kind == "UTF8":
            return (2, value.encode("utf-8")) if isinstance(value, str) else None
        if kind == "BLOB":
            return (2, bytes(value)) if isinstance(value, (bytes, bytearray, memoryview)) else None
        return None

    def encode_item(self, scope: int, name: str, value: Any) -> Optional[bytes]:
        row = next((candidate for candidate in self.scopes.get(scope, {}).values() if candidate["name"] == name), None)
        if row is None:
            _warn(f"unknown schema item {name}")
            return None
        if row["sub"] > 0:
            kind = _type_name(row["type"])
            if kind == "VARIADIC":
                if not isinstance(value, list):
                    return None
                content = self.encode_scope(row["sub"], value, True)
            else:
                if not isinstance(value, dict):
                    return None
                content = self.encode_scope(row["sub"], value, False)
            return None if content is None else self.write_vlu(row["item"] * 4 + 3) + content + b"\0"
        primitive = self.primitive_encode(row, value)
        if primitive is _SKIP:
            return _SKIP
        if primitive is _INVALID:
            return None
        if primitive is None:
            return None
        lc, payload = primitive
        head = self.write_vlu(row["item"] * 4 + lc)
        return head + (self.write_vlu(len(payload)) if lc == 2 else b"") + payload

    def encode_scope(self, scope: int, value: Any, variadic: bool) -> Optional[bytes]:
        output = bytearray()
        if variadic:
            if not isinstance(value, list):
                return None
            entries = []
            for entry in value:
                if isinstance(entry, str):
                    entries.append((entry, True))
                elif isinstance(entry, dict) and len(entry) == 1:
                    name = next(iter(entry))
                    entries.append((name, entry[name]))
                else:
                    return None
        else:
            if not isinstance(value, dict):
                return None
            entries = list(value.items())
        active_name = None
        for name, item_value in entries:
            row = next((candidate for candidate in self.scopes.get(scope, {}).values() if candidate["name"] == name), None)
            if row is None:
                return None
            sequence = row.get("sequence", False)
            if sequence and not isinstance(item_value, list):
                return None
            values = item_value if sequence else [item_value]
            encoded_values = bytearray()
            for element in values:
                encoded = self.encode_item(scope, name, element)
                if encoded is _SKIP:
                    continue
                if encoded is None:
                    return None
                encoded_values.extend(encoded)
            if not encoded_values:
                continue
            if variadic and sequence and active_name == name:
                output.extend(b"\x01\x00")
            output.extend(encoded_values)
            active_name = name if sequence else None
        return bytes(output)

    def encode(self, data: Any) -> Optional[bytes]:
        if not isinstance(data, list):
            return None
        content = self.encode_scope(0, data, True)
        return None if content is None else content + b"\0"


def decode(schema: Any, binary: bytes, strict: bool = False, error_callback: Any = None) -> Optional[List[Any]]:
    """Decode a complete simple-TLV message, returning Python-native values."""
    return _Codec(schema, strict, error_callback).decode(binary)


def encode(schema: Any, data: Any, strict: bool = False, error_callback: Any = None) -> Optional[bytes]:
    """Encode Python-native values as a complete simple-TLV message."""
    return _Codec(schema, strict, error_callback).encode(data)


def encode_tl(length: int, width: Optional[int] = None) -> bytes:
    """Encode a canonical TL, or an exact-width patchable TL when width is supplied."""
    if not isinstance(length, int) or isinstance(length, bool) or length < 0:
        raise ValueError("TL length requires a non-negative integer")
    if width is None:
        return b"\x01" + _Codec.write_vlu(length)
    if not isinstance(width, int) or isinstance(width, bool) or width < 1 or length >= 1 << (7 * width):
        raise ValueError("TL length does not fit the requested width")
    payload = bytearray()
    for index in range(width):
        payload.append((length & 0x7F) | (0x80 if index + 1 < width else 0))
        length >>= 7
    return b"\x01" + bytes(payload)


def patch_tl(binary: bytearray, value_offset: int, width: int, length: int) -> bool:
    """Patch an exact-width TL value in place without resizing the bytearray."""
    if not isinstance(binary, bytearray) or not all(isinstance(value, int) and not isinstance(value, bool) for value in (value_offset, width, length)):
        return False
    if value_offset < 0 or width < 1 or length < 0 or value_offset + width > len(binary) or length >= 1 << (7 * width):
        return False
    if any(bool(binary[value_offset + index] & 0x80) != (index + 1 < width) for index in range(width)):
        return False
    for index in range(width):
        binary[value_offset + index] = (length & 0x7F) | (0x80 if index + 1 < width else 0)
        length >>= 7
    return True


__all__ = ["decode", "encode", "encode_tl", "patch_tl", "permissive_error_callback", "strict_error_callback",
           "SCHEMA_CLAMP_MIN", "SCHEMA_CLAMP_MAX", "DESTINATION_CLAMP_MIN",
           "DESTINATION_CLAMP_MAX", "SOURCE_TYPE_WIDER", "FLAG_FALSE_OMITTED",
           "MALFORMED_ITEM", "SCHEMA_UNKNOWN_ITEM", "UNSAFE_WIRE_STRUCTURE",
           "COLLECTION_TAG_CHECK", "INVALID_TL_HINT"]
