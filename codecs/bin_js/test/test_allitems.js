'use strict';

const assert = require('assert');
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
  { test_blob: [0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90, 0x12, 0x34, 0x56, 0x78, 0x90] }, 'test_flag'
];
const messageHex = 'a01f a51f00 a91f878e02 ad1ff9f17d b21f041f854541 be1f087a702fd3fcb02840 b61f1061626364c3b6c3a4c3b5c3bcc3b8c3a5 ba1f0f123456789012345678901234567890 a01f 00';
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
assert.strictEqual(decoded[8], 'test_flag');

const variadic = [{ test_variadic: ['a_flag', 'a_flag', 'a_flag'] }];
const variadicHex = 'c302 a01f a01f a01f 00 00';
assert.strictEqual(hex(codec.encode(schema, variadic)), variadicHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(variadicHex)), variadic);

const collection = [{ test_collection: { a_flag: true, a_bool: false, a_sint: -456 } }];
const collectionHex = '2b a01f a51f00 ad1fb87c 00 00';
assert.strictEqual(hex(codec.encode(schema, collection)), collectionHex.replace(/ /g, ''));
assert.deepStrictEqual(codec.decode(schema, bytes(collectionHex)), collection);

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

console.log('JavaScript allitems tests passed: 25');
