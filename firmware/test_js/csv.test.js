const fs = require('fs'), assert = require('assert'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/page.h'), 'utf8');
const block = n => src.split(`//${n}-BEGIN`)[1].split(`//${n}-END`)[0];
const { toCSV, parseCSV } = new Function(block('CSV') + '; return {toCSV,parseCSV};')();
const validate = new Function(block('VALIDATE') + '; return validate;')();
const ch = st => ({ v: 5, i: 100, p: 500, st });
const log = Array.from({ length: 100 }, (_, j) => ({ t: 1.8e9 + j, S: { panel: ch('ok'), bat: ch('ok'), load: ch(j === 3 ? 'out_of_range' : 'ok') } }));

// ida y vuelta: conserva fecha y valores; la fila fuera de rango se descarta y se cuenta
const r = parseCSV(toCSV(log));
assert.equal(r.log.length, 99); assert.equal(r.oor, 1); assert.equal(r.log[1].t, 1.8e9 + 1);
assert.deepEqual(r.log[0].S.panel, { v: 5, i: 100, p: 500 });

// CSV antiguo (sin estado ni fecha), con CRLF y cabecera repetida
const H = 't_ms,panel_v,panel_ma,panel_mw,bat_v,bat_ma,bat_mw,load_v,load_ma,load_mw';
const rows = Array.from({ length: 100 }, (_, j) => `${j * 1000},5,100,500,4,100,400,5,0,0`).join('\r\n');
const old = parseCSV(`# shunt_ohm=0.1\r\n${H}\r\n${rows}\r\n${H}\r\n`);
assert.equal(old.log.length, 100); assert.equal(old.oor, null); assert.equal(old.log[99].t, 99);
const cfg = { crit: { stab: true }, panel: {} };
assert.equal(validate(old.log, cfg, old.oor).rows[0].res, 'inc');
assert.equal(validate(old.log, cfg, 0).rows[0].res, 'pass');
assert.equal(validate([...old.log, ...old.log], cfg, null).rows[0].res, 'fail'); // t_ms que retrocede

for (const bad of ['', 'hola', 't_ms,panel_v\n1,2', H + '\n', H + '\n0,5,,500,4,100,400,5,0,0', '1,2\n' + H])
  assert.throws(() => parseCSV(bad), Error, JSON.stringify(bad));
// CSV que genera la placa (meter_logic: csv_preamble + csv_row): la fecha y los valores se leen igual
const b = parseCSV('# shunt_ohm=0.10,fw=9.9,t0=2027-01-15T08:00:00Z\nt_ms,panel_v,panel_ma,panel_mw,panel_st,bat_v,bat_ma,bat_mw,bat_st,load_v,load_ma,load_mw,load_st\n1000,5.000,50.0,250.0,ok,4.000,-50.0,-200.0,ok,5.000,1000.0,5000.0,ok\n');
assert.equal(b.log[0].t, 1800000001); assert.equal(b.oor, 0); assert.equal(b.log[0].S.bat.i, -50);
console.log('csv: OK');
