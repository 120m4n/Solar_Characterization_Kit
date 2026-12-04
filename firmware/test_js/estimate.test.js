// Prueba de estimate() en el host: node firmware/test_js/estimate.test.js
const fs = require('fs'), assert = require('assert'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/page.h'), 'utf8');
const code = src.split('//ESTIMATE-BEGIN')[1].split('//ESTIMATE-END')[0];
const { soc, estimate } = new Function(code + '; return {soc,estimate};')();
const b = { mah: 1000, cutV: 3 };
assert.equal(soc(3.0), 0); assert.equal(soc(4.2), 100); assert.equal(soc(2.5), 0); assert.equal(soc(3.7), 40);
assert.equal(estimate(b, 3.7, 0.4, -1.5).st, 'idle');      // reposo
assert.equal(estimate(b, 3.7, 50, -185).st, 'idle');       // cargando
assert.equal(estimate({ mah: '', cutV: 3 }, 3.7, -50, 185).st, 'nocap');
assert.equal(estimate(b, 2.9, -50, 145).st, 'cut');
// 1000 mAh a 3.7 V al 40 % = 1.48 Wh; a 148 mW → 10 h
const r = estimate(b, 3.7, -40, 148); assert.equal(r.st, 'ok'); assert.ok(Math.abs(r.h - 10) < 1e-9); assert.ok(r.lo < r.h && r.hi > r.h);
console.log('estimate: OK');
