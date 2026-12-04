// Prueba de estimate() en el host: node firmware/test_js/estimate.test.js
const fs = require('fs'), assert = require('assert'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/page.h'), 'utf8');
const code = src.split('//ESTIMATE-BEGIN')[1].split('//ESTIMATE-END')[0];
const { soc, estimate, discharge } = new Function(code + '; return {soc,estimate,discharge};')();
const b = { mah: 1000, cutV: 3 };
assert.equal(soc(3.0), 0); assert.equal(soc(4.2), 100); assert.equal(soc(2.5), 0); assert.equal(soc(3.7), 40);
assert.equal(estimate(b, 3.7, 0.4, -1.5).st, 'idle');      // reposo
assert.equal(estimate(b, 3.7, 50, -185).st, 'idle');       // cargando
assert.equal(estimate({ mah: '', cutV: 3 }, 3.7, -50, 185).st, 'nocap');
assert.equal(estimate(b, 2.9, -50, 145).st, 'cut');
// 1000 mAh a 3.7 V al 40 % = 1.48 Wh; a 148 mW → 10 h
const r = estimate(b, 3.7, -40, 148); assert.equal(r.st, 'ok'); assert.ok(Math.abs(r.h - 10) < 1e-9); assert.ok(r.lo < r.h && r.hi > r.h);
const L = (n, v0, dv, i) => Array.from({ length: n }, (_, k) => ({ t: 1000 + k, S: { bat: { v: v0 - dv * k, i, p: v0 * i } } }));
assert.equal(discharge([], b).st, 'none'); assert.equal(discharge(L(30, 3.7, 0, 5), b).st, 'none');
assert.equal(discharge(L(30, 3.7, 0.001, -40), b).st, 'short'); assert.equal(discharge(L(120, 3.7, 0, -40), b).st, 'flat');
const d = discharge(L(121, 3.7, 0.001, -40), b); assert.equal(d.st, 'ok');           // 1 mV/s => 3.58 V a los 120 s
assert.ok(Math.abs(d.slope + 0.001) < 1e-9 && Math.abs(d.h - (3.58 - 3) / 0.001 / 3600) < 1e-6); assert.ok(d.hc > 0);
assert.equal(discharge(L(121, 3.05, 0.001, -40), b).st, 'cut');
console.log('estimate: OK');
