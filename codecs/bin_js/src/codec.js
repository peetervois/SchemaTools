(function (root, factory) {
  if (typeof module === 'object' && module.exports) {
    module.exports = factory();
  } else {
    root.TschCodec = factory();
  }
}(typeof window !== 'undefined' ? window : (typeof globalThis !== 'undefined' ? globalThis : this), function () {
  'use strict';

  var MAX_SAFE = Number.MAX_SAFE_INTEGER;
  var FLOAT32_MAX = 3.4028234663852886e38;
  var SKIP = {};
  var INVALID = {};
  var REASONS = Object.freeze({
    SCHEMA_CLAMP_MIN: 'SCHEMA_CLAMP_MIN', SCHEMA_CLAMP_MAX: 'SCHEMA_CLAMP_MAX',
    DESTINATION_CLAMP_MIN: 'DESTINATION_CLAMP_MIN', DESTINATION_CLAMP_MAX: 'DESTINATION_CLAMP_MAX',
    SOURCE_TYPE_WIDER: 'SOURCE_TYPE_WIDER', FLAG_FALSE_OMITTED: 'FLAG_FALSE_OMITTED',
    MALFORMED_ITEM: 'MALFORMED_ITEM', SCHEMA_UNKNOWN_ITEM: 'SCHEMA_UNKNOWN_ITEM',
    UNSAFE_WIRE_STRUCTURE: 'UNSAFE_WIRE_STRUCTURE', COLLECTION_TAG_CHECK: 'COLLECTION_TAG_CHECK',
    INVALID_TL_HINT: 'INVALID_TL_HINT'
  });

  function fail(message) {
    if (typeof console !== 'undefined' && console.error) { console.error('TschCodec: ' + message); }
    return null;
  }

  function permissiveErrorCallback(reason, details) {
    if (typeof console !== 'undefined' && console.error) { console.error('TschCodec: ' + reason + (details && details.message ? ': ' + details.message : '')); }
    return false;
  }

  function strictErrorCallback(reason, details) {
    permissiveErrorCallback(reason, details);
    return reason === REASONS.SCHEMA_CLAMP_MIN || reason === REASONS.SCHEMA_CLAMP_MAX ||
      reason === REASONS.DESTINATION_CLAMP_MIN || reason === REASONS.DESTINATION_CLAMP_MAX ||
      reason === REASONS.SOURCE_TYPE_WIDER || reason === REASONS.FLAG_FALSE_OMITTED ||
      reason === REASONS.UNSAFE_WIRE_STRUCTURE || reason === REASONS.COLLECTION_TAG_CHECK ||
      reason === REASONS.INVALID_TL_HINT;
  }

  function report(ctx, reason, details, probe) {
    var veto = !!ctx.errorCallback(reason, details || {});
    if (!probe || veto) { ctx.hasErrors = true; }
    return veto;
  }

  function rowsOf(schema) {
    if (Array.isArray(schema)) { return schema; }
    if (schema && Array.isArray(schema.schema)) { return schema.schema; }
    return null;
  }

  function prepare(schema, options) {
    var rows = rowsOf(schema);
    if (!rows || !rows.length) { return null; }
    var byScope = new Map();
    for (var i = 0; i < rows.length; ++i) {
      var row = rows[i];
      if (!row || !Number.isSafeInteger(row.item) || row.item < 0 || typeof row.name !== 'string' ||
          typeof row.type !== 'string' || !Number.isInteger(row.sub) || !Number.isInteger(row.next) ||
          (row.sequence !== undefined && typeof row.sequence !== 'boolean')) { return null; }
      if (row.item === 0 && (typeName(row.type) === 'FLAG' || typeName(row.type) === 'BOOL' || integerBounds(typeName(row.type)))) { return null; }
    }
    for (var j = 0; j < rows.length; ++j) {
      var parent = rows[j];
      var scopeKey = j === 0 ? 0 : parent.sub;
      if (j === 0 || parent.sub > 0) {
        var start = j === 0 ? parent.sub : parent.sub;
        var map = new Map();
        var idx = start;
        while (idx > 0 && rows[idx]) {
          map.set(rows[idx].item, rows[idx]);
          idx = rows[idx].next;
        }
        byScope.set(scopeKey, map);
      }
    }
    options = options || {};
    return { rows: rows, byScope: byScope, hasErrors: false,
      errorCallback: typeof options.errorCallback === 'function' ? options.errorCallback : (options.strict ? strictErrorCallback : permissiveErrorCallback) };
  }

  function typeName(type) {
    if (typeof type !== 'string') { return ''; }
    return type.toUpperCase();
  }

  function integerBounds(type) {
    var match = /^(U|S)INT(8|16|32|64)$/.exec(type);
    if (!match) { return null; }
    var bits = Number(match[2]);
    if (match[1] === 'U') { return { min: 0, max: bits === 64 ? MAX_SAFE : Math.pow(2, bits) - 1, signed: false }; }
    return { min: bits === 64 ? -MAX_SAFE : -Math.pow(2, bits - 1), max: bits === 64 ? MAX_SAFE : Math.pow(2, bits - 1) - 1, signed: true };
  }

  function clampInteger(ctx, row, value) {
    var bounds = integerBounds(typeName(row.type));
    if (!bounds || !Number.isFinite(value)) { return INVALID; }
    value = Math.trunc(value);
    if (value < bounds.min) {
      var vetoMin = report(ctx, REASONS.SCHEMA_CLAMP_MIN, { row: row, originalValue: value });
      return { value: bounds.min, veto: vetoMin };
    }
    if (value > bounds.max) {
      var vetoMax = report(ctx, REASONS.SCHEMA_CLAMP_MAX, { row: row, originalValue: value });
      return { value: bounds.max, veto: vetoMax };
    }
    return { value: value, veto: false };
  }

  function readVlu(data, pos) {
    var value = 0;
    var shift = 0;
    while (pos < data.length) {
      var byte = data[pos++];
      var part = byte & 0x7f;
      if (shift >= 53 || (part * Math.pow(2, shift) > MAX_SAFE - value)) { return null; }
      value += part * Math.pow(2, shift);
      if ((byte & 0x80) === 0) { return { value: value, pos: pos }; }
      shift += 7;
      if (shift > 56) { return null; }
    }
    return null;
  }

  function writeVlu(value) {
    if (!Number.isSafeInteger(value) || value < 0) { return null; }
    var out = [];
    do {
      var byte = value % 128;
      value = Math.floor(value / 128);
      if (value > 0) { byte |= 0x80; }
      out.push(byte);
    } while (value > 0);
    return out;
  }

  function readSint(bytes) {
    // Eight seven-bit groups suffice for every safe signed Number.
    if (!bytes.length || bytes.length > 8) { return null; }
    // Accumulate from the sign end so negative values never need an unsafe
    // unsigned intermediate before their sign extension is subtracted.
    var value = (bytes[bytes.length - 1] & 0x40) !== 0 ? -1 : 0;
    for (var i = bytes.length - 1; i >= 0; --i) {
      value = value * 128 + (bytes[i] & 0x7f);
      if (!Number.isSafeInteger(value)) { return null; }
    }
    return value;
  }

  function writeSint(value) {
    if (!Number.isSafeInteger(value)) { return null; }
    var out = [];
    var more = true;
    while (more) {
      var byte = ((value % 128) + 128) % 128;
      value = Math.floor(value / 128);
      if (value === 0 && (byte & 0x40) === 0) { more = false; }
      else if (value === -1 && (byte & 0x40) !== 0) { more = false; }
      else { byte |= 0x80; }
      out.push(byte);
    }
    return out;
  }

  function parseItem(data, pos) {
    var itemStart = pos;
    var tagValue = readVlu(data, pos);
    if (!tagValue) { return null; }
    pos = tagValue.pos;
    if (tagValue.value === 0) { return { end: true, start: itemStart, pos: pos }; }
    var lc = tagValue.value % 4;
    var tag = Math.floor(tagValue.value / 4);
    if (lc === 3) { return { tag: tag, lc: lc, children: [], start: itemStart, pos: pos }; }
    if (lc === 0) { return { tag: tag, lc: lc, bytes: new Uint8Array(0), start: itemStart, pos: pos }; }
    if (lc === 1) {
      var start = pos;
      while (pos < data.length && (data[pos++] & 0x80) !== 0) {}
      if (pos > data.length || (pos === start) || (data[pos - 1] & 0x80) !== 0) { return null; }
      return { tag: tag, lc: lc, bytes: data.slice(start, pos), start: itemStart, pos: pos };
    }
    var length = readVlu(data, pos);
    if (!length || length.value > data.length - length.pos) { return null; }
    var end = length.pos + length.value;
    return { tag: tag, lc: lc, bytes: data.slice(length.pos, end), start: itemStart, pos: end };
  }

  function parseScope(data, pos, nested) {
    var items = [];
    while (pos < data.length) {
      var item = parseItem(data, pos);
      if (!item) { return null; }
      pos = item.pos;
      if (item.end) {
        validateTlItems(items, item.start);
        return { items: items, pos: pos, closed: true };
      }
      if (item.lc === 3) {
        var child = parseScope(data, pos, true);
        if (!child || !child.closed) { return null; }
        item.children = child.items;
        pos = child.pos;
      }
      item.endPos = pos;
      items.push(item);
    }
    if (!nested) { validateTlItems(items, pos); }
    return nested ? null : { items: items, pos: pos, closed: false };
  }

  function validateTlItems(items, scopeEnd) {
    var boundaries = new Set([scopeEnd]);
    for (var i = 0; i < items.length; ++i) { boundaries.add(items[i].start); }
    for (var j = 0; j < items.length; ++j) {
      var item = items[j];
      if (item.tag === 0 && item.lc === 1) {
        var decoded = readVlu(item.bytes, 0);
        var blockEnd = decoded && decoded.pos === item.bytes.length ? item.endPos + decoded.value : -1;
        item.tlValid = blockEnd >= item.endPos && boundaries.has(blockEnd);
      }
    }
  }

  function decodePrimitive(ctx, row, item) {
    var type = typeName(row.type);
    if (type === 'FLAG') { return item.lc === 0 ? true : null; }
    var integer = integerBounds(type);
    if ((type === 'BOOL' || integer) && item.lc !== 1) { return null; }
    if ((type === 'FLOAT32' || type === 'FLOAT64' || type === 'UTF8' || type === 'BLOB') && item.lc !== 2) { return null; }
    if (type === 'BOOL') {
      for (var b = 0; b < item.bytes.length; ++b) { if (item.bytes[b] !== 0) { return true; } }
      return false;
    }
    if (integer && !integer.signed) {
      var uint = readVlu(item.bytes, 0);
      if (!uint || uint.pos !== item.bytes.length) { return null; }
      var clampedUint = clampInteger(ctx, row, uint.value);
      return clampedUint === INVALID || clampedUint.veto ? INVALID : clampedUint.value;
    }
    if (integer && integer.signed) {
      var sint = readSint(item.bytes);
      if (sint === null) { return null; }
      var clampedSint = clampInteger(ctx, row, sint);
      return clampedSint === INVALID || clampedSint.veto ? INVALID : clampedSint.value;
    }
    if (type === 'FLOAT32' || type === 'FLOAT64') {
      if (item.bytes.length !== 4 && item.bytes.length !== 8) { return null; }
      var view = new DataView(item.bytes.buffer, item.bytes.byteOffset, item.bytes.byteLength);
      var floatValue = item.bytes.length === 4 ? view.getFloat32(0, true) : view.getFloat64(0, true);
      if (Number.isNaN(floatValue)) { return SKIP; }
      if (floatValue === Infinity) { return item.bytes.length === 4 ? FLOAT32_MAX : Number.MAX_VALUE; }
      if (floatValue === -Infinity) { return item.bytes.length === 4 ? -FLOAT32_MAX : -Number.MAX_VALUE; }
      return floatValue;
    }
    if (type === 'UTF8') {
      return new TextDecoder('utf-8', { fatal: false }).decode(item.bytes);
    }
    if (type === 'BLOB') { return Array.prototype.slice.call(item.bytes); }
    return null;
  }

  function decodeScope(ctx, scopeIndex, items, variadic) {
    var result = variadic ? [] : {};
    var seen = new Set();
    var activeName = null;
    for (var i = 0; i < items.length; ++i) {
      var item = items[i];
      if (item.tag === 0 && item.lc === 1) {
        if (!item.tlValid) { report(ctx, REASONS.INVALID_TL_HINT, { item: item, message: 'TL does not end at a same-scope item boundary' }); }
        if (variadic) { activeName = null; }
        continue;
      }
      var row = ctx.byScope.get(scopeIndex) && ctx.byScope.get(scopeIndex).get(item.tag);
      if (!row) { report(ctx, REASONS.SCHEMA_UNKNOWN_ITEM, { item: item, message: 'tag ' + item.tag }); if (variadic) { activeName = null; } continue; }
      if (!variadic && !row.sequence && seen.has(row.name) && report(ctx, REASONS.COLLECTION_TAG_CHECK, { row: row, item: item }, true)) { continue; }
      seen.add(row.name);
      var value;
      if (row.sub > 0) {
        value = decodeScope(ctx, row.sub, item.children || [], typeName(row.type) === 'VARIADIC');
      } else {
        value = decodePrimitive(ctx, row, item);
      }
      if (value === SKIP) { continue; }
      if (value === INVALID) { return null; }
      if (value === null) { return null; }
      if (variadic) {
        if (row.sequence && activeName === row.name) { result[result.length - 1][row.name].push(value); }
        else if (row.sequence) { var sequence = {}; sequence[row.name] = [value]; result.push(sequence); }
        else { result.push(typeName(row.type) === 'FLAG' ? row.name : (function () { var x = {}; x[row.name] = value; return x; }())); }
        activeName = row.sequence ? row.name : null;
      } else {
        if (row.sequence) {
          if (!Object.prototype.hasOwnProperty.call(result, row.name)) { result[row.name] = []; }
          result[row.name].push(value);
        } else { result[row.name] = value; }
      }
    }
    return result;
  }

  function decode(schema, binary, options) {
    var ctx = prepare(schema, options);
    if (!ctx || !(binary instanceof Uint8Array)) { return fail('invalid schema or binary message'); }
    var parsed = parseScope(binary, 0, false);
    if (!parsed) { report(ctx, REASONS.UNSAFE_WIRE_STRUCTURE, { message: 'malformed simple-TLV message' }); return null; }
    var result = decodeScope(ctx, 0, parsed.items, true);
    return result === null ? fail('schema value conversion failed') : result;
  }

  function encodePrimitive(ctx, row, value) {
    var type = typeName(row.type);
    if (type === 'FLAG') {
      if (value === true) { return { lc: 0, bytes: [] }; }
      return report(ctx, REASONS.FLAG_FALSE_OMITTED, { row: row, originalValue: value }) ? INVALID : SKIP;
    }
    if (type === 'BOOL') { return typeof value === 'boolean' ? { lc: 1, bytes: writeVlu(value ? 1 : 0) } : null; }
    var integer = integerBounds(type);
    if (integer) {
      if (typeof value !== 'number' || !Number.isFinite(value) || !Number.isSafeInteger(Math.trunc(value))) { return null; }
      var clamped = clampInteger(ctx, row, value);
      if (clamped === INVALID || clamped.veto) { return INVALID; }
      return { lc: 1, bytes: integer.signed ? writeSint(clamped.value) : writeVlu(clamped.value) };
    }
    if (type === 'FLOAT32' || type === 'FLOAT64') {
      if (typeof value !== 'number') { return null; }
      if (Number.isNaN(value)) { return SKIP; }
      var floatBytes = new Uint8Array(type === 'FLOAT32' ? 4 : 8);
      var limit = type === 'FLOAT32' ? FLOAT32_MAX : Number.MAX_VALUE;
      if (value === Infinity || value > limit) { value = limit; }
      if (value === -Infinity || value < -limit) { value = -limit; }
      if (type === 'FLOAT32') { new DataView(floatBytes.buffer).setFloat32(0, value, true); }
      else { new DataView(floatBytes.buffer).setFloat64(0, value, true); }
      return { lc: 2, bytes: Array.prototype.slice.call(floatBytes) };
    }
    if (type === 'UTF8') {
      if (typeof value !== 'string') { return null; }
      return { lc: 2, bytes: Array.prototype.slice.call(new TextEncoder().encode(value)) };
    }
    if (type === 'BLOB') {
      if (!Array.isArray(value) || value.some(function (x) { return !Number.isInteger(x) || x < 0 || x > 255; })) { return null; }
      return { lc: 2, bytes: value.slice() };
    }
    return null;
  }

  function encodeItem(ctx, scopeIndex, name, value) {
    var map = ctx.byScope.get(scopeIndex);
    var row = map && Array.from(map.values()).find(function (r) { return r.name === name; });
    if (!row) { fail('unknown schema item ' + name); return null; }
    var head;
    if (row.sub > 0) {
      if (!Array.isArray(value) && (value === null || typeof value !== 'object')) { return null; }
      var children = encodeScope(ctx, row.sub, value, typeName(row.type) === 'VARIADIC');
      if (children === null) { return null; }
      head = writeVlu(row.item * 4 + 3);
      return head.concat(children, [0]);
    }
    var primitive = encodePrimitive(ctx, row, value);
    if (primitive === SKIP) { return SKIP; }
    if (primitive === INVALID) { return null; }
    if (!primitive) { return null; }
    head = writeVlu(row.item * 4 + primitive.lc);
    if (primitive.lc === 2) { head = head.concat(writeVlu(primitive.bytes.length)); }
    return head.concat(primitive.bytes);
  }

  function encodeScope(ctx, scopeIndex, value, variadic) {
    var out = [];
    var activeName = null;
    function appendEntry(name, entryValue) {
      var map = ctx.byScope.get(scopeIndex);
      var row = map && Array.from(map.values()).find(function (candidate) { return candidate.name === name; });
      if (!row) { return false; }
      if (row.sequence && !Array.isArray(entryValue)) { return false; }
      var values = row.sequence ? entryValue : [entryValue];
      var encodedValues = [];
      for (var k = 0; k < values.length; ++k) {
        var encoded = encodeItem(ctx, scopeIndex, name, values[k]);
        if (encoded === SKIP) { continue; }
        if (!encoded) { return false; }
        encodedValues = encodedValues.concat(encoded);
      }
      if (!encodedValues.length) { return true; }
      if (variadic && row.sequence && activeName === name) { out = out.concat([1, 0]); }
      out = out.concat(encodedValues);
      activeName = row.sequence ? name : null;
      return true;
    }
    if (variadic) {
      if (!Array.isArray(value)) { return null; }
      for (var i = 0; i < value.length; ++i) {
        var entry = value[i];
        if (typeof entry === 'string') {
          if (!appendEntry(entry, true)) { return null; }
        } else if (entry && typeof entry === 'object' && !Array.isArray(entry) && Object.keys(entry).length === 1) {
          var key = Object.keys(entry)[0];
          if (!appendEntry(key, entry[key])) { return null; }
        } else { return null; }
      }
      return out;
    }
    if (!value || typeof value !== 'object' || Array.isArray(value)) { return null; }
    var keys = Object.keys(value);
    for (var j = 0; j < keys.length; ++j) {
      if (!appendEntry(keys[j], value[keys[j]])) { return null; }
    }
    return out;
  }

  function encode(schema, data, options) {
    var ctx = prepare(schema, options);
    if (!ctx || !Array.isArray(data)) { return fail('invalid schema or root JSON array'); }
    var bytes = encodeScope(ctx, 0, data, true);
    return bytes === null ? fail('JSON value conversion failed') : new Uint8Array(bytes.concat([0]));
  }

  function encodeTl(length, width) {
    if (!Number.isSafeInteger(length) || length < 0) { return null; }
    var value = writeVlu(length);
    if (width === undefined) { return Uint8Array.from([1].concat(value)); }
    if (!Number.isSafeInteger(width) || width < 1 || width > 8 || length >= Math.pow(2, width * 7)) { return null; }
    value = [];
    for (var i = 0; i < width; ++i) {
      value.push((length % 128) | (i + 1 < width ? 0x80 : 0));
      length = Math.floor(length / 128);
    }
    return Uint8Array.from([1].concat(value));
  }

  function patchTl(binary, valueOffset, width, length) {
    if (!(binary instanceof Uint8Array) || !Number.isSafeInteger(valueOffset) || !Number.isSafeInteger(width) || !Number.isSafeInteger(length) ||
        valueOffset < 0 || width < 1 || width > 8 || length < 0 || valueOffset + width > binary.length || length >= Math.pow(2, width * 7)) { return false; }
    for (var i = 0; i < width; ++i) {
      if (((binary[valueOffset + i] & 0x80) !== 0) !== (i + 1 < width)) { return false; }
    }
    for (var j = 0; j < width; ++j) {
      binary[valueOffset + j] = (length % 128) | (j + 1 < width ? 0x80 : 0);
      length = Math.floor(length / 128);
    }
    return true;
  }

  return { decode: decode, encode: encode, encodeTl: encodeTl, patchTl: patchTl, reasons: REASONS,
    permissiveErrorCallback: permissiveErrorCallback, strictErrorCallback: strictErrorCallback };
}));
