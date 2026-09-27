'use strict';

const assert = require('assert');
const fs = require('fs');
const vm = require('vm');
const codec = require('../src/codec.js');
const schema = JSON.parse(fs.readFileSync(__dirname + '/tschema_device_info_schema.json', 'utf8'));

function bytes(hex) {
  return Uint8Array.from(hex.match(/[0-9a-f]{2}/gi).map((x) => parseInt(x, 16)));
}

const data = [{ info: {
  msglen: 140,
  name: 'device',
  slice: { orig: 0, data: [0x61, 0x62, 0x63] },
  schbin: [{ schrow: { idx: 1, name: 'info' } }]
} }];
const expected = bytes('03058c010a0664657669636523090006036162630027071d010a04696e666f00000000');
const encoded = codec.encode(schema, data);
assert(encoded instanceof Uint8Array);
assert.deepStrictEqual(Array.from(encoded), Array.from(expected));
assert.deepStrictEqual(codec.decode(schema, encoded), data);
assert.deepStrictEqual(codec.decode(schema, encoded.slice(0, -1)), data);

const unknown = Uint8Array.from([0x4c, 0x00]);
assert.deepStrictEqual(codec.decode(schema, unknown), []);
assert.strictEqual(codec.decode(schema, Uint8Array.from([0x02])), null);
assert.strictEqual(codec.encode(schema, [{ info: { name: 'x', bad: 1 } }]), null);
assert.strictEqual(codec.encode(schema, [{ info: { slice: { data: [256] } } }]), null);

const tlMessage = Uint8Array.from([0x01, 0x00].concat(Array.from(expected)));
assert.deepStrictEqual(codec.decode(schema, tlMessage), data);
const tlReasons = [];
const invalidTlMessage = Uint8Array.from([0x01, 0x01].concat(Array.from(expected)));
assert.deepStrictEqual(codec.decode(schema, invalidTlMessage, { errorCallback: (reason) => { tlReasons.push(reason); return false; } }), data);
assert(tlReasons.includes(codec.reasons.INVALID_TL_HINT));
assert.deepStrictEqual(Array.from(codec.encodeTl(300, 3)), [0x01, 0xac, 0x82, 0x00]);
const reservedTl = codec.encodeTl(0, 3);
assert(codec.patchTl(reservedTl, 1, 3, 300));
assert.deepStrictEqual(Array.from(reservedTl), [0x01, 0xac, 0x82, 0x00]);

const browserContext = { console: console, Uint8Array: Uint8Array, TextEncoder: TextEncoder, TextDecoder: TextDecoder,
  DataView: DataView, Number: Number, Map: Map, Set: Set, Array: Array, Math: Math };
browserContext.window = browserContext;
vm.runInNewContext(fs.readFileSync(__dirname + '/../src/codec.js', 'utf8'), browserContext);
assert.strictEqual(typeof browserContext.TschCodec.decode, 'function');
assert.strictEqual(typeof browserContext.TschCodec.encode, 'function');

console.log('JavaScript codec tests passed: 13');
