'use strict';

const assert = require('assert');
const { randomBytes } = require('crypto');
const fs = require('fs');
const codec = require('../src/codec.js');
const schema = JSON.parse(fs.readFileSync(__dirname + '/tschema_allitems_schema.json', 'utf8'));

function bytes(hex) {
  return Uint8Array.from(hex.match(/[0-9a-f]{2}/gi).map((item) => parseInt(item, 16)));
}

function hex(binary) {
  return Buffer.from(binary).toString('hex');
}

function close(actual, expected, tolerance) {
  assert(Math.abs(actual - expected) <= tolerance, actual + ' differs from ' + expected);
}

const message = [
  'test_flag', { test_bool: false }, { test_uint: 34567 }, { test_sint: -34567 },
  { test_float32: 12.345 }, { test_float64: 12.345678901234567 }, { test_utf8: 'abcdöäõüøå' },
  { test_blob: [0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90] },
  { test_uint16: 65535 }, { test_uint32: 4294967295 }, { test_uint8: 255 },
  { test_sint16: -32768 }, { test_sint32: -2147483648 }, { test_sint8: -128 }, 'test_flag'
];
const messageHex = 'a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 c11fffff03 c51fffffffff0f c91fff01 cd1f80807e d11f8080808078 d51f807f a01f 00';
assert.strictEqual(hex(codec.encode(schema, message)), messageHex.replace(/ /g, ''));
const decoded = codec.decode(schema, bytes(messageHex));
assert.strictEqual(decoded[0], 'test_flag');
assert.strictEqual(decoded[1].test_bool, false);
assert.strictEqual(decoded[2].test_uint, 34567);
assert.strictEqual(decoded[3].test_sint, -34567);
close(decoded[4].test_float32, 12.345, 0.0005);
assert.strictEqual(decoded[5].test_float64, 12.345678901234567);
assert.deepStrictEqual(decoded[6], { test_utf8: 'abcdöäõüøå' });
assert.deepStrictEqual(decoded[7], message[7]);
assert.deepStrictEqual(decoded.slice(8, 14), message.slice(8, 14));
assert.strictEqual(decoded[14], 'test_flag');

for (const [name, minimum, wireHex] of [
  ['test_sint16', -32768, 'cd1f80807e 00'],
  ['test_sint32', -2147483648, 'd11f8080808078 00']
]) {
  const minimumMessage = [{ [name]: minimum }];
  assert.strictEqual(hex(codec.encode(schema, minimumMessage)), wireHex.replace(/ /g, ''), name + ' minimum wire encoding');
  assert.deepStrictEqual(codec.decode(schema, bytes(wireHex), { strict: true }), minimumMessage, name + ' fixed wire decoding');
}

// Shared boundary values and literal payloads also tested in C, PHP, and Python 3.
const sint64Cases = [
  [-281474976710655, '81808080808040'],
  [-281474976710656, '80808080808040'],
  [-281474976710657, 'ffffffffffffbf7f'],
  [-9007199254740990, '8280808080808070'],
  [-9007199254740991, '8180808080808070'],
  [0, '00'],
  [281474976710655, 'ffffffffffff3f'],
  [281474976710656, '808080808080c000'],
  [281474976710657, '818080808080c000'],
  [9007199254740990, 'feffffffffffff0f'],
  [9007199254740991, 'ffffffffffffff0f']
];
for (const [value, payloadHex] of sint64Cases) {
  const native = [{ test_sint: value }];
  const wireHex = 'ad1f' + payloadHex + '00';
  assert.strictEqual(hex(codec.encode(schema, native)), wireHex, value + ' SINT64 encoding');
  assert.deepStrictEqual(codec.decode(schema, bytes(wireHex)), native, value + ' SINT64 decoding');
  assert.deepStrictEqual(codec.decode(schema, bytes(wireHex), { strict: true }), native, value + ' strict SINT64 decoding');
}

// Sample both signs at each payload size, with extra samples at 53 bits.
const randomMagnitudeBits = [6, 13, 20, 27, 34, 41, 48, 53, 53, 53];
const strict = { strict: true };
for (const bitCount of randomMagnitudeBits) {
  const highBit = 1n << BigInt(bitCount - 1);
  for (const sign of [-1, 1]) {
    const lowerBits = randomBytes(8).readBigUInt64LE() & (highBit - 1n);
    const value = sign * Number(highBit | lowerBits);
    const native = [{ test_sint: value }];
    const wire = codec.encode(schema, native, strict);
    assert(wire instanceof Uint8Array, value + ' random SINT64 encoding');
    assert.deepStrictEqual(codec.decode(schema, wire, strict), native,
      value + ' random SINT64 round trip, wire ' + hex(wire));
  }
}

// These valid SINT64 values exceed the Number API's intentional safe range.
// Strings retain their exact mathematical values in the test description.
const unsafeSint64Cases = [
  ['-9007199254740992', '8080808080808070'],
  ['-9007199254740993', 'ffffffffffffff6f'],
  ['9007199254740992', '8080808080808010'],
  ['9007199254740993', '8180808080808010'],
  ['-9223372036854775808', '8080808080808080807f'],
  ['9223372036854775807', 'ffffffffffffffffff00']
];
for (const [decimal, payloadHex] of unsafeSint64Cases) {
  for (const options of [undefined, { strict: true }]) {
    assert.strictEqual(codec.decode(schema, bytes('ad1f' + payloadHex + '00'), options), null, decimal + ' unsafe SINT64 decoding');
    assert.strictEqual(codec.encode(schema, [{ test_sint: Number(decimal) }], options), null, decimal + ' unsafe SINT64 encoding');
  }
}

// Redundant sign bits cannot extend the decoder's eight-byte payload limit.
const overlongSint64 = bytes('ad1f ffffffffffffffff7f 00'); // -1 in nine bytes
assert.strictEqual(codec.decode(schema, overlongSint64), null);
assert.strictEqual(codec.decode(schema, overlongSint64, { strict: true }), null);

const variadic = [{ test_variadic: ['a_flag', 'a_flag', 'a_flag'] }];
const variadicHex = 'c302 a01f a01f a01f 00 00';
assert.strictEqual(hex(codec.encode(schema, variadic)), variadicHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(variadicHex)), variadic);

const collection = [{ test_collection: { a_flag: true, a_bool: false, a_sint: -456 } }];
const collectionHex = '2b a01f a51f00 ad1fb87c 00 00';
assert.strictEqual(hex(codec.encode(schema, collection)), collectionHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(collectionHex)), collection);

const rootSequence = [{ test_root_sequence: [1, 2] }];
const rootSequenceHex = 'd91f01 d91f02 00';
assert.strictEqual(hex(codec.encode(schema, rootSequence)), rootSequenceHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(rootSequenceHex), { strict: true }), rootSequence);
assert.strictEqual(hex(codec.encode(schema, [{ test_root_sequence: [] }])), '00');
assert.deepStrictEqual(codec.decode(schema, bytes('00')), []);

const sequenceCollectionHex = '2b 5101 a51f00 5102 54 54 00 00';
const sequenceCollection = [{ test_collection: { a_sequence: [1, 2], a_bool: false, a_flags: [true, true] } }];
assert.deepStrictEqual(codec.decode(schema, bytes(sequenceCollectionHex), { strict: true }), sequenceCollection);
assert.strictEqual(hex(codec.encode(schema, sequenceCollection)), '2b51015102a51f0054540000');
assert.deepStrictEqual(codec.decode(schema, bytes('2b 5101 0100 5102 00 00'), { strict: true }),
  [{ test_collection: { a_sequence: [1, 2] } }]);

const sequenceVariadic = [{ test_variadic: [{ a_sequence: [1, 2] }, { a_bool: false }, { a_sequence: [3] }] }];
const sequenceVariadicHex = 'c302 5101 5102 a51f00 5103 00 00';
assert.strictEqual(hex(codec.encode(schema, sequenceVariadic)), sequenceVariadicHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(sequenceVariadicHex), { strict: true }), sequenceVariadic);
const adjacentRuns = [{ test_variadic: [{ a_sequence: [1, 2] }, { a_sequence: [3] }] }];
const adjacentRunsHex = 'c302 5101 5102 0100 5103 00 00';
assert.strictEqual(hex(codec.encode(schema, adjacentRuns)), adjacentRunsHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(adjacentRunsHex), { strict: true }), adjacentRuns);
assert.deepStrictEqual(codec.decode(schema, bytes('c302 5101 6500 5102 00 00'), { strict: true }),
  [{ test_variadic: [{ a_sequence: [1] }, { a_sequence: [2] }] }]);

const complexSequence = [{ test_collection_sequence: [{ a_sequence: [1] }, { a_sequence: [2] }] }];
const complexSequenceHex = 'df1f 5101 00 df1f 5102 00 00';
assert.strictEqual(hex(codec.encode(schema, complexSequence)), complexSequenceHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(complexSequenceHex), { strict: true }), complexSequence);
assert.deepStrictEqual(codec.decode(schema, bytes('df1f 5101 0100 5102 00 df1f 5103 00 00'), { strict: true }),
  [{ test_collection_sequence: [{ a_sequence: [1, 2] }, { a_sequence: [3] }] }]);

// Each direct [name] declaration has its own literal complete-message wire image.
const sequenceTypeCases = [
  ['seq_flag', [true, true], '50 50 00'],
  ['seq_bool', [false, true], '5500 5501 00'],
  ['seq_uint8', [1, 2], '5901 5902 00'],
  ['seq_uint16', [1, 2], '5d01 5d02 00'],
  ['seq_uint32', [1, 2], '6101 6102 00'],
  ['seq_uint64', [1, 2], '6501 6502 00'],
  ['seq_sint8', [-1, 1], '697f 6901 00'],
  ['seq_sint16', [-1, 1], '6d7f 6d01 00'],
  ['seq_sint32', [-1, 1], '717f 7101 00'],
  ['seq_sint64', [-1, 1], '757f 7501 00'],
  ['seq_float32', [1.5, -2.0], '7a040000c03f 7a04000000c0 00'],
  ['seq_float64', [1.5, -2.0], '7e08000000000000f83f 7e0800000000000000c0 00'],
  ['seq_utf8', ['A', 'é'], '82010141 820102c3a9 00'],
  ['seq_blob', [[0, 255], [1]], '86010200ff 86010101 00'],
  ['seq_blob', [[], [255]], '860100 860101ff 00'],
  ['seq_collection', [{ value: 1 }, { value: 2 }], '8b01 0501 00 8b01 0502 00 00'],
  ['seq_variadic', [[{ value: 1 }], [{ value: 2 }]], '8f01 0501 00 8f01 0502 00 00']
];
for (const [name, values, expectedHex] of sequenceTypeCases) {
  const native = [{ [name]: values }];
  assert.strictEqual(hex(codec.encode(schema, native)), expectedHex.replace(/ /g, ''), name + ' encode');
  assert.deepStrictEqual(codec.decode(schema, bytes(expectedHex), { strict: true }), native, name + ' decode');
}
const complexRunCases = [
  ['seq_collection', { value: 1 }, { value: 2 }, '8b01 0501 00 0100 8b01 0502 00 00'],
  ['seq_variadic', [{ value: 1 }], [{ value: 2 }], '8f01 0501 00 0100 8f01 0502 00 00']
];
for (const [name, first, second, expectedHex] of complexRunCases) {
  const native = [{ [name]: [first] }, { [name]: [second] }];
  assert.strictEqual(hex(codec.encode(schema, native)), expectedHex.replace(/ /g, ''), name + ' TL-separated encode');
  assert.deepStrictEqual(codec.decode(schema, bytes(expectedHex), { strict: true }), native, name + ' TL-separated decode');
}
const emptyBlob = [{ test_blob: [] }];
const emptyBlobHex = 'ba1f00 00';
assert.strictEqual(hex(codec.encode(schema, emptyBlob)), emptyBlobHex.replace(/ /g, ''), 'empty BLOB encode');
assert.deepStrictEqual(codec.decode(schema, bytes(emptyBlobHex), { strict: true }), emptyBlob, 'empty BLOB decode');

const nonFinite = [
  { test_float32: NaN }, { test_float32: Infinity }, { test_float32: -Infinity },
  { test_float64: NaN }, { test_float64: Infinity }, { test_float64: -Infinity }
];
const nonFiniteHex = 'b21f04ffff7f7f b21f04ffff7fff be1f08ffffffffffffef7f be1f08ffffffffffffefff 00';
assert.strictEqual(hex(codec.encode(schema, nonFinite)), nonFiniteHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(nonFiniteHex)), [
  { test_float32: 3.4028234663852886e38 }, { test_float32: -3.4028234663852886e38 },
  { test_float64: Number.MAX_VALUE }, { test_float64: -Number.MAX_VALUE }
]);
const wireNonFiniteHex = 'b21f040000c07f b21f040000807f b21f04000080ff be1f08000000000000f87f be1f08000000000000f07f be1f08000000000000f0ff 00';
assert.deepStrictEqual(codec.decode(schema, bytes(wireNonFiniteHex)), codec.decode(schema, bytes(nonFiniteHex)));

const evolved = schema.map((row) => Object.assign({}, row));
evolved.find((row) => row.name === 'test_float32').type = 'FLOAT64';
evolved.find((row) => row.name === 'test_float64').type = 'FLOAT32';
const evolvedDecoded = codec.decode(evolved, bytes(messageHex));
close(evolvedDecoded[4].test_float32, 12.345, 0.0005);
assert.strictEqual(evolvedDecoded[5].test_float64, 12.345678901234567);

const policyReasons = [];
const acceptPolicy = { errorCallback: (reason) => { policyReasons.push(reason); return false; } };
const uint8OverflowHex = 'c91fff01 00';
assert.strictEqual(hex(codec.encode(schema, [{ test_uint8: 300 }], acceptPolicy)), uint8OverflowHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes('c91fac02 00'), acceptPolicy), [{ test_uint8: 255 }]);
assert(policyReasons.filter((reason) => reason === codec.reasons.SCHEMA_CLAMP_MAX).length === 2);
assert.strictEqual(codec.encode(schema, [{ test_uint8: 300 }], { strict: true }), null);
assert.strictEqual(codec.decode(schema, bytes('c91fac02 00'), { strict: true }), null);
assert.strictEqual(hex(codec.encode(schema, [{ test_flag: false }], acceptPolicy)), '00');
assert.strictEqual(codec.encode(schema, [{ test_flag: false }], { strict: true }), null);

console.log('JavaScript allitems tests passed: ' + (55 + 3 * sint64Cases.length + 4 * randomMagnitudeBits.length + 4 * unsafeSint64Cases.length + 2 * sequenceTypeCases.length + 2 * complexRunCases.length));
