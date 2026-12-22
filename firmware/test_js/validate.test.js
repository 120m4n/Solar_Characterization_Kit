// Prueba de validate() en el host: node firmware/test_js/validate.test.js
const fs = require('fs'), assert = require('assert'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/page.h'), 'utf8');
const code = src.split('//VALIDATE-BEGIN')[1].split('//VALIDATE-END')[0];
const validate = new Function(code + '; return validate;')();

const S = (pv, pi, bv, bi, li) => ({ panel: { v: pv, i: pi, p: pv * pi }, bat: { v: bv, i: bi, p: bv * bi }, load: { v: bv, i: li, p: bv * li } });
const mk = (n, s) => Array.from({ length: n }, (_, k) => ({ t: k, S: s }));
const base = (crit, panel = {}) => ({ irr: false, panel: { voc: '', isc: '', vmp: '', imp: '', pnom: '', ...panel }, crit: { eff: false, effMode: 'abs', effMin: 85, effK: .9, cut: false, cutV: 4.2, cutTol: .05, idle: false, idleMa: 2, stab: false, pmax: false, pPct: 70, voc: false, vocTol: 10, ...crit } });
const res = (r, id) => r.rows.find(x => x.id === id).res;

// 1 h al 90 %: panel 5 V·1000 mA = 5000 mW; batería 4.0 V·1000 mA... => 4000 mW; carga 4.0 V·125 mA = 500 mW
let log = mk(3600, S(5, 1000, 4.0, 1000, 125));
let r = validate(log, base({ eff: true }), 0);
assert.equal(res(r, 'eff'), 'pass'); assert.equal(r.verdict, 'PASS');
r = validate(log, base({ eff: true, effMin: 95 }), 0);
assert.equal(res(r, 'eff'), 'fail'); assert.equal(r.verdict, 'FAIL');
// lineal: ratio Vbat/Vpanel = 0.8, η = 90 %; límite 0.9*80 = 72 → pass
assert.equal(res(validate(log, base({ eff: true, effMode: 'lin' }), 0), 'eff'), 'pass');
// poca energía => inconcluso
assert.equal(res(validate(mk(10, S(5, 1000, 4, 1000, 0)), base({ eff: true }), 0), 'eff'), 'inc');
// corte: no llegó / llegó / se pasó
assert.equal(res(validate(log, base({ cut: true }), 0), 'cut'), 'inc');
assert.equal(res(validate(mk(5, S(5, 100, 4.21, 100, 0)), base({ cut: true }), 0), 'cut'), 'pass');
assert.equal(res(validate(mk(5, S(5, 100, 4.35, 100, 0)), base({ cut: true }), 0), 'cut'), 'fail');
// reposo: panel a 0 V con 1 mA de la batería
assert.equal(res(validate(mk(20, S(0, 0, 3.8, -1, 0)), base({ idle: true }), 0), 'idle'), 'pass');
assert.equal(res(validate(mk(20, S(0, 0, 3.8, -5, 0)), base({ idle: true }), 0), 'idle'), 'fail');
assert.equal(res(validate(mk(3, S(0, 0, 3.8, -1, 0)), base({ idle: true }), 0), 'idle'), 'inc');
// estabilidad
assert.equal(res(validate(mk(100, S(5, 100, 4, 100, 0)), base({ stab: true }), 0), 'stab'), 'pass');
assert.equal(res(validate(mk(100, S(5, 100, 4, 100, 0)), base({ stab: true }), 2), 'stab'), 'fail');
const gap = mk(100, S(5, 100, 4, 100, 0)); gap.slice(50).forEach(h => h.t += 30);
assert.equal(res(validate(gap, base({ stab: true }), 0), 'stab'), 'fail');
// panel: pmax exige sol fuerte; voc con corriente ~0
const pl = mk(5, S(6.3, 1, 3.8, 0, 0)).concat(mk(5, S(5, 160, 3.8, 0, 0)));
let c = base({ pmax: true, voc: true }, { pnom: 1, voc: 6.2 });
assert.equal(res(validate(pl, c, 0), 'pmax'), 'inc');
c.irr = true;
r = validate(pl, c, 0);
assert.equal(res(r, 'pmax'), 'pass'); assert.equal(res(r, 'voc'), 'pass');
c.panel.pnom = 2; assert.equal(res(validate(pl, c, 0), 'pmax'), 'fail');
c.panel.voc = 8; assert.equal(res(validate(pl, c, 0), 'voc'), 'fail');
// sin criterios o sin datos
assert.equal(validate(log, base({}), 0).verdict, 'INCONCLUSO');
assert.equal(validate([], base({ eff: true, cut: true, idle: true, stab: true }), 0).verdict, 'INCONCLUSO');
console.log('validate: OK');
