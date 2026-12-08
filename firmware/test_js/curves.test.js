const fs = require('fs'), assert = require('assert'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/page.h'), 'utf8');
const code = src.split('//CURVES-BEGIN')[1].split('//CURVES-END')[0];
const { bucket, stride, rint, cumWh, yRange, autoRange } = new Function(code + '; return {bucket,stride,rint,cumWh,yRange,autoRange};')();
const P = Array.from({ length: 1000 }, (_, j) => [j, j * 2]);
const b = bucket(P, 100); assert.equal(b.length, 100); assert.deepEqual(b[0], [4.5, 9]); assert.equal(bucket(P, 5000), P);
const s = stride(P, 100); assert.equal(s.length, 100); assert.deepEqual(s[1], [10, 20]); assert.equal(stride(P, 5000), P);
const V = Array.from({ length: 50 }, (_, j) => { const i = -300 + j * 5; return [i, 4 + 0.0005 * i]; });   // 0.5 Ω, V0 = 4 V
const r = rint(V); assert.equal(r.st, 'ok'); assert.ok(Math.abs(r.r - 0.5) < 1e-9 && Math.abs(r.v0 - 4) < 1e-9 && r.r2 > 0.999);
assert.equal(rint(V.slice(0, 10)).st, 'few'); assert.equal(rint(V.map(p => [-100, p[1]])).st, 'flat');
assert.equal(rint(V.map(p => [p[0], 4 - 0.0005 * p[0]])).st, 'noisy');                                        // pendiente negativa: no es resistencia
const L = Array.from({ length: 3601 }, (_, j) => ({ t: j, S: { bat: { p: 1000 } } }));
assert.ok(Math.abs(cumWh(L, 'bat')[3600][1] - 1) < 1e-9);                                                      // 1000 mW * 1 h = 1 Wh
const G = [{ t: 0, S: { bat: { p: 1000 } } }, { t: 100, S: { bat: { p: 1000 } } }]; assert.equal(cumWh(G, 'bat')[1][1], 0);   // hueco > 5 s
console.log('curves: OK');

assert.deepEqual(yRange(['1', '3'], [0, 8]), [1, 3]);
for (const bad of [undefined, ['', '3'], ['1', ''], ['3', '1']]) assert.deepEqual(yRange(bad, [0, 8]), [0, 8]);
console.log('yRange ok');

assert.equal(autoRange([], 1), null);
for (const v of [[810, 830], [-797, 3133], [4.99, 5.01], [0, 0], [823]]) {
  const [lo, hi] = autoRange(v, 0.1);
  assert.ok(lo <= Math.min(...v) && hi >= Math.max(...v) && hi - lo >= 0.1 - 1e-9, `${v} -> ${lo},${hi}`);
  if (Math.min(...v) >= 0) assert.ok(lo >= 0);
}
console.log('autoRange ok');
