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

  function fail(message) {
    if (typeof console !== 'undefined' && console.error) { console.error('TschCodec: ' + message); }
    return null;
  }

  function rowsOf(schema) {
    if (Array.isArray(schema)) { return schema; }
    if (schema && Array.isArray(schema.schema)) { return schema.schema; }
    return null;
  }

  function prepare(schema) {
    var rows = rowsOf(schema);
    if (!rows || !rows.length) { return null; }
    var byScope = new Map();
    for (var i = 0; i < rows.length; ++i) {
      var row = rows[i];
      if (!row || !Number.isSafeInteger(row.item) || row.item < 0 || typeof row.name !== 'string' ||
          typeof row.type !== 'string' || !Number.isInteger(row.sub) || !Number.isInteger(row.next)) { return null; }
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
    return { rows: rows, byScope: byScope };
  }

  function typeName(type) {
    if (typeof type !== 'string') { return ''; }
    return type.split('-', 1)[0].toUpperCase();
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
    if (!bytes.length) { return null; }
    var value = 0;
    var shift = 0;
    for (var i = 0; i < bytes.length; ++i) {
      var part = bytes[i] & 0x7f;
      if (shift >= 53 || part * Math.pow(2, shift) > MAX_SAFE) { return null; }
      value += part * Math.pow(2, shift);
      shift += 7;
    }
    if ((bytes[bytes.length - 1] & 0x40) !== 0) {
      value -= Math.pow(2, shift);
    }
    return Number.isSafeInteger(value) ? value : null;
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
    var tagValue = readVlu(data, pos);
    if (!tagValue) { return null; }
    pos = tagValue.pos;
    if (tagValue.value === 0) { return { end: true, pos: pos }; }
    var lc = tagValue.value % 4;
    var tag = Math.floor(tagValue.value / 4);
    if (lc === 3) { return { tag: tag, lc: lc, children: [], pos: pos }; }
    if (lc === 0) { return { tag: tag, lc: lc, bytes: new Uint8Array(0), pos: pos }; }
    if (lc === 1) {
      var start = pos;
      while (pos < data.length && (data[pos++] & 0x80) !== 0) {}
      if (pos > data.length || (pos === start) || (data[pos - 1] & 0x80) !== 0) { return null; }
      return { tag: tag, lc: lc, bytes: data.slice(start, pos), pos: pos };
    }
    var length = readVlu(data, pos);
    if (!length || length.value > data.length - length.pos) { return null; }
    var end = length.pos + length.value;
    return { tag: tag, lc: lc, bytes: data.slice(length.pos, end), pos: end };
  }

  function parseScope(data, pos, nested) {
    var items = [];
    while (pos < data.length) {
      var item = parseItem(data, pos);
      if (!item) { return null; }
      pos = item.pos;
      if (item.end) { return { items: items, pos: pos, closed: true }; }
      if (item.lc === 3) {
        var child = parseScope(data, pos, true);
        if (!child || !child.closed) { return null; }
        item.children = child.items;
        pos = child.pos;
      }
      items.push(item);
    }
    return nested ? null : { items: items, pos: pos, closed: false };
  }

  function decodePrimitive(row, item) {
    var type = typeName(row.type);
    if (type === 'FLAG') { return item.lc === 0 ? true : null; }
    if ((type === 'BOOL' || type === 'UINT' || type === 'SINT') && item.lc !== 1) { return null; }
    if ((type === 'FLOAT32' || type === 'FLOAT64' || type === 'UTF8' || type === 'BLOB') && item.lc !== 2) { return null; }
    if (type === 'BOOL') {
      for (var b = 0; b < item.bytes.length; ++b) { if (item.bytes[b] !== 0) { return true; } }
      return false;
    }
    if (type === 'UINT') {
      var uint = readVlu(item.bytes, 0);
      return uint && uint.pos === item.bytes.length ? uint.value : null;
    }
    if (type === 'SINT') {
      return readSint(item.bytes);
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
    for (var i = 0; i < items.length; ++i) {
      var item = items[i];
      var row = ctx.byScope.get(scopeIndex) && ctx.byScope.get(scopeIndex).get(item.tag);
      if (!row) { fail('skipping unknown item tag ' + item.tag + ' (LC ' + item.lc + ')'); continue; }
      if (!variadic && seen.has(row.name)) { fail('skipping duplicate collection item ' + row.name); continue; }
      seen.add(row.name);
      var value;
      if (row.sub > 0) {
        value = decodeScope(ctx, row.sub, item.children || [], typeName(row.type) === 'VARIADIC');
      } else {
        value = decodePrimitive(row, item);
      }
      if (value === SKIP) { continue; }
      if (value === null) { return null; }
      if (variadic) {
        result.push(typeName(row.type) === 'FLAG' ? row.name : (row.sub > 0 || typeName(row.type) !== 'FLAG' ? (function () { var x = {}; x[row.name] = value; return x; }()) : row.name));
      } else {
        result[row.name] = value;
      }
    }
    return result;
  }

  function decode(schema, binary) {
    var ctx = prepare(schema);
    if (!ctx || !(binary instanceof Uint8Array)) { return fail('invalid schema or binary message'); }
    try {
      var parsed = parseScope(binary, 0, false);
      if (!parsed) { return fail('malformed simple-TLV message'); }
      var result = decodeScope(ctx, 0, parsed.items, true);
      return result === null ? fail('schema value conversion failed') : result;
    } catch (e) { return fail(e.message); }
  }

  function encodePrimitive(row, value) {
    var type = typeName(row.type);
    if (type === 'FLAG') { return value === true ? { lc: 0, bytes: [] } : null; }
    if (type === 'BOOL') { return typeof value === 'boolean' ? { lc: 1, bytes: writeVlu(value ? 1 : 0) } : null; }
    if (type === 'UINT') { return Number.isSafeInteger(value) && value >= 0 ? { lc: 1, bytes: writeVlu(value) } : null; }
    if (type === 'SINT') { return Number.isSafeInteger(value) ? { lc: 1, bytes: writeSint(value) } : null; }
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
    var primitive = encodePrimitive(row, value);
    if (primitive === SKIP) { return SKIP; }
    if (!primitive) { return null; }
    head = writeVlu(row.item * 4 + primitive.lc);
    if (primitive.lc === 2) { head = head.concat(writeVlu(primitive.bytes.length)); }
    return head.concat(primitive.bytes);
  }

  function encodeScope(ctx, scopeIndex, value, variadic) {
    var out = [];
    if (variadic) {
      if (!Array.isArray(value)) { return null; }
      for (var i = 0; i < value.length; ++i) {
        var entry = value[i];
        if (typeof entry === 'string') {
          var flag = encodeItem(ctx, scopeIndex, entry, true);
          if (flag === SKIP) { continue; }
          if (!flag) { return null; }
          out = out.concat(flag);
        } else if (entry && typeof entry === 'object' && !Array.isArray(entry) && Object.keys(entry).length === 1) {
          var key = Object.keys(entry)[0];
          var encoded = encodeItem(ctx, scopeIndex, key, entry[key]);
          if (encoded === SKIP) { continue; }
          if (!encoded) { return null; }
          out = out.concat(encoded);
        } else { return null; }
      }
      return out;
    }
    if (!value || typeof value !== 'object' || Array.isArray(value)) { return null; }
    var keys = Object.keys(value);
    for (var j = 0; j < keys.length; ++j) {
      var encodedItem = encodeItem(ctx, scopeIndex, keys[j], value[keys[j]]);
      if (encodedItem === SKIP) { continue; }
      if (!encodedItem) { return null; }
      out = out.concat(encodedItem);
    }
    return out;
  }

  function encode(schema, data) {
    var ctx = prepare(schema);
    if (!ctx || !Array.isArray(data)) { return fail('invalid schema or root JSON array'); }
    try {
      var bytes = encodeScope(ctx, 0, data, true);
      return bytes === null ? fail('JSON value conversion failed') : new Uint8Array(bytes.concat([0]));
    } catch (e) { return fail(e.message); }
  }

  return { decode: decode, encode: encode };
}));
