"""Pruebas del análisis: pytest analysis/ (la de paridad necesita node)."""
import json
import random
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).parent))
import analyze as A  # noqa: E402

PAGE = Path(__file__).parent.parent / 'firmware' / 'src' / 'page.h'
HEADER = 't_ms,panel_v,panel_ma,panel_mw,bat_v,bat_ma,bat_mw,load_v,load_ma,load_mw'


def sample(t, pv, pi, bv, bi, li):
    """Una muestra como la leería el análisis; la carga cuelga de la batería (misma tensión)."""
    return {'t': t, 'panel': dict(v=pv, i=pi, p=pv * pi), 'bat': dict(v=bv, i=bi, p=bv * bi),
            'load': dict(v=bv, i=li, p=bv * li)}


def const(n, *args):
    return [sample(k, *args) for k in range(n)]


def to_csv(rows, st=None):
    lines = ['# shunt_ohm=0.1,fw=0.2.0', HEADER + (',panel_st,bat_st,load_st' if st else '')]
    for r in rows:
        cells = [round(r['t'] * 1000)] + [r[k][f] for k in A.CH for f in ('v', 'i', 'p')]
        lines.append(','.join(map(str, cells)) + (',' + ','.join(st) if st else ''))
    return '\n'.join(lines) + '\n'


def res(r, id_):
    return next(x['res'] for x in r['rows'] if x['id'] == id_)


def test_parse_and_energy():
    rows, meta, dropped = A.parse_csv(to_csv(const(3601, 5, 1000, 4.0, 1000, 125)))
    assert meta == {'shunt_ohm': '0.1', 'fw': '0.2.0'} and dropped is None and len(rows) == 3601
    en = A.analyze(rows, {})['energy']
    assert en['panel']['wh'] == pytest.approx(5.0) and en['panel']['ah'] == pytest.approx(1.0)   # 5 W y 1 A durante 1 h
    assert en['bat']['wh'] == pytest.approx(4.0) and en['load']['wh'] == pytest.approx(0.5)
    assert en['panel']['peak_mw'] == 5000


def test_parse_drops_non_ok_rows_and_repeated_headers():
    text = to_csv(const(2, 5, 100, 4, 100, 10), st=('ok', 'ok', 'ok')) + HEADER + ',panel_st,bat_st,load_st\n' \
           + '2000,5,100,500,4,100,400,4,10,40,ok,out_of_range,ok\n'
    rows, _, dropped = A.parse_csv(text)
    assert len(rows) == 2 and dropped == 1
    assert A.analyze(const(100, 5, 100, 4, 100, 10), {'stab': True}, dropped=1)['rows'][0]['res'] == 'fail'


@pytest.mark.parametrize('text', ['', '1,2,3\n', 't_ms,panel_v\n1,2\n', HEADER + '\n1,2,x\n'])
def test_parse_errors(text):
    with pytest.raises(ValueError):
        A.parse_csv(text)


def test_efficiency():
    log = const(3600, 5, 1000, 4.0, 1000, 125)            # η = 90 %
    assert A.analyze(log, {'eff': True})['verdict'] == 'PASS'
    assert A.analyze(log, {'eff': True, 'eff_min': 95})['verdict'] == 'FAIL'
    assert res(A.analyze(log, {'eff': True, 'eff_mode': 'lin'}), 'eff') == 'pass'   # límite 0,9·(4/5)·100 = 72 %
    assert res(A.analyze(const(10, 5, 1000, 4, 1000, 0), {'eff': True}), 'eff') == 'inc'


def test_cut_idle_stability():
    log = const(3600, 5, 1000, 4.0, 1000, 125)
    assert res(A.analyze(log, {'cut': True}), 'cut') == 'inc'
    assert res(A.analyze(const(5, 5, 100, 4.21, 100, 0), {'cut': True}), 'cut') == 'pass'
    assert res(A.analyze(const(5, 5, 100, 4.35, 100, 0), {'cut': True}), 'cut') == 'fail'
    assert res(A.analyze(const(20, 0, 0, 3.8, -1, 0), {'idle': True}), 'idle') == 'pass'
    assert res(A.analyze(const(20, 0, 0, 3.8, -5, 0), {'idle': True}), 'idle') == 'fail'
    assert res(A.analyze(const(3, 0, 0, 3.8, -1, 0), {'idle': True}), 'idle') == 'inc'
    assert res(A.analyze(log, {'stab': True}), 'stab') == 'pass'
    assert res(A.analyze(const(30, 5, 1, 4, 1, 0), {'stab': True}), 'stab') == 'inc'
    gap = const(40, 5, 1, 4, 1, 0) + [sample(k + 50, 5, 1, 4, 1, 0) for k in range(40)]   # hueco de 11 s
    r = A.analyze(gap, {'stab': True})
    assert res(r, 'stab') == 'fail' and r['stats']['gaps'] == 1 and r['stats']['gap_s'] == pytest.approx(11)


def test_panel_criteria():
    log = const(10, 5.0, 400, 4, 100, 0)                                   # 2000 mW, Voc = 5 V
    assert res(A.analyze(log, {'pmax': True}), 'pmax') == 'inc'            # sin nominal
    assert res(A.analyze(log, {'pmax': True}, {'pnom': 2.5}), 'pmax') == 'inc'          # sin --irr
    assert res(A.analyze(log, {'pmax': True}, {'pnom': 2.5}, irr=True), 'pmax') == 'pass'   # 80 %
    assert res(A.analyze(log, {'pmax': True}, {'vmp': 5, 'imp': 800}, irr=True), 'pmax') == 'fail'   # 50 %
    voc = const(10, 6.4, 0, 4, 0, 0)
    assert res(A.analyze(voc, {'voc': True}, {'voc': 6.5}), 'voc') == 'pass'
    assert res(A.analyze(voc, {'voc': True}, {'voc': 8}), 'voc') == 'fail'
    assert res(A.analyze(voc, {'voc': True}), 'voc') == 'inc'
    assert A.analyze(voc, {})['verdict'] == 'INCONCLUSO'                    # sin criterios activos


# --- paridad con validate() de la interfaz -------------------------------------------------------
JS = r"""
const fs = require('fs');
const code = fs.readFileSync(process.argv[1], 'utf8').split('//VALIDATE-BEGIN')[1].split('//VALIDATE-END')[0];
const validate = new Function(code + '; return validate;')();
const { log, cfg, oor } = JSON.parse(fs.readFileSync(0, 'utf8'));
console.log(JSON.stringify(validate(log, cfg, oor)));
"""
CAMEL = dict(eff_mode='effMode', eff_min='effMin', eff_k='effK', cut_v='cutV', cut_tol='cutTol',
             idle_ma='idleMa', p_pct='pPct', voc_tol='vocTol')


def random_log(seed):
    """Registro aleatorio; la semilla cambia huecos, techo de tensión, reposo y potencia para cubrir pass/fail/inc."""
    rnd, t, out = random.Random(seed), 0.0, []
    vmax = (4.0, 4.22, 4.4)[seed % 3]                                      # sin llegar al corte / dentro / pasado
    for _ in range(1500):
        t += rnd.choice([1] * 30 + [7]) if seed % 2 == 0 else 1            # con y sin huecos > 5 s
        pv = rnd.choice([0.2, 5.8, 6.1, 6.4]) + rnd.random() * 0.1
        pi = 0.0 if pv < 1 or rnd.random() < 0.05 else rnd.uniform(100, 600)   # algún instante sin corriente: Voc
        bv, li = rnd.uniform(3.6, vmax), rnd.uniform(0, 60)
        bi = rnd.uniform(-1.5, 0) if pv < 1 and seed % 3 == 0 else rnd.uniform(-60, 250)
        k = {1: 0.8, 3: 0.93}.get(seed % 4)                                   # eficiencia ~80 % o ~93 % (carga + batería)
        if k and pv >= 1:
            bi = k * pv * pi / bv - li
        out.append(sample(t, pv, pi, bv, bi, li))
    return out


NEEDS_NODE = pytest.mark.skipif(not shutil.which('node'), reason='node no está instalado')


def compare_with_interface(log, crit, panel, irr=False, dropped=0):
    """Ejecuta validate() de page.h con node sobre el mismo registro y exige el mismo resultado que analyze()."""
    py = A.analyze(log, crit, panel, irr, dropped)
    cfg = dict(irr=irr, panel={**dict(voc='', isc='', vmp='', imp='', pnom=''), **panel},
               crit={**dict(eff=False, effMode='abs', effMin=85, effK=0.9, cut=False, cutV=4.2, cutTol=0.05, idle=False,
                            idleMa=2, stab=False, pmax=False, pPct=70, voc=False, vocTol=10),
                     **{CAMEL.get(k, k): v for k, v in crit.items()}})
    js_log = [{'t': r['t'], 'S': {k: r[k] for k in A.CH}} for r in log]
    out = subprocess.run(['node', '-e', JS, str(PAGE)], input=json.dumps(dict(log=js_log, cfg=cfg, oor=dropped)),
                         capture_output=True, text=True, check=True).stdout
    js = json.loads(out)
    assert py['verdict'] == js['verdict']
    assert {r['id']: r['res'] for r in py['rows']} == {r['id']: r['res'] for r in js['rows']}
    for k_py, k_js in (('wp', 'wp'), ('wchg', 'wchg'), ('wl', 'wl'), ('dur', 'dur'), ('eta', 'eta'),
                       ('pmax', 'pMax'), ('voc', 'vOc'), ('vb', 'vb'), ('gaps', 'gaps')):
        assert py['stats'][k_py] == pytest.approx(js['stats'][k_js])
    return py


@NEEDS_NODE
@pytest.mark.parametrize('seed', range(8))
@pytest.mark.parametrize('crit', [
    dict(eff=True, cut=True, idle=True, stab=True),
    dict(eff=True, eff_mode='lin', eff_k=0.9, cut=True, idle=True, stab=True),
    dict(pmax=True, voc=True, stab=True),
])
def test_matches_interface_random(seed, crit):
    voc = 6.4 if seed % 2 == 0 else 5.0
    compare_with_interface(random_log(seed), crit, dict(voc=voc, pnom=(1.5, 3.0, 8.0)[seed % 3]), seed % 2 == 0, seed % 3)


def eff_log(eta):
    """1 h con el panel a 5 V·1 A y toda la energía útil por la batería a 4 V, con rendimiento `eta` (%)."""
    return const(3600, 5, 1000, 4.0, eta / 100 * 5000 / 4.0, 0)


# Justo a ambos lados de cada umbral: los datos aleatorios casi nunca caen ahí.
@NEEDS_NODE
@pytest.mark.parametrize('eta', [84.9, 85.0, 85.1])
def test_matches_interface_eff_abs_boundary(eta):
    compare_with_interface(eff_log(eta), dict(eff=True), {})


@NEEDS_NODE
@pytest.mark.parametrize('eta', [71.9, 72.0, 72.1])                         # límite lineal: 0,9 · 4/5 · 100 = 72 %
def test_matches_interface_eff_lin_boundary(eta):
    compare_with_interface(eff_log(eta), dict(eff=True, eff_mode='lin'), {})


@NEEDS_NODE
@pytest.mark.parametrize('vb', [4.14, 4.15, 4.17, 4.25, 4.26])              # 4,2 ± 0,05
def test_matches_interface_cut_boundary(vb):
    compare_with_interface(const(5, 5, 100, vb, 100, 0), dict(cut=True), {})


@NEEDS_NODE
@pytest.mark.parametrize('pi', [1.5, 1.99, 2.0, 2.5])                       # |I| < 2 mA cuenta como circuito abierto
def test_matches_interface_open_circuit_boundary(pi):
    r = compare_with_interface(const(20, 6.0, pi, 4, 0, 0), dict(voc=True), dict(voc=6.0))
    assert res(r, 'voc') == ('pass' if pi < 2 else 'inc')


@NEEDS_NODE
@pytest.mark.parametrize('dt', [5, 5.1])                                    # un hueco de más de 5 s es un evento
def test_matches_interface_gap_boundary(dt):
    log = const(40, 5, 1, 4, 1, 0) + [sample(39 + dt + k, 5, 1, 4, 1, 0) for k in range(40)]
    r = compare_with_interface(log, dict(stab=True), {})
    assert res(r, 'stab') == ('pass' if dt == 5 else 'fail')


@NEEDS_NODE
def test_csv_without_status_cannot_verify_stability():
    log = const(100, 5, 1, 4, 1, 0)
    rows, _, dropped = A.parse_csv(to_csv(log))
    assert dropped is None
    assert res(compare_with_interface(rows, dict(stab=True), {}, dropped=dropped), 'stab') == 'inc'
    gap = rows + [sample(200, 5, 1, 4, 1, 0)]                                  # un hueco sigue siendo fallo
    assert res(compare_with_interface(gap, dict(stab=True), {}, dropped=None), 'stab') == 'fail'
    assert A.parse_csv(to_csv(log, st=('ok', 'ok', 'ok')))[2] == 0


# --- línea de órdenes ------------------------------------------------------------------------------
def run_cli(tmp_path, rows, argv, capsys):
    f = tmp_path / 'solar.csv'
    f.write_text(to_csv(rows, st=('ok', 'ok', 'ok')))
    code = A.main([str(f), *argv])
    return code, capsys.readouterr().out


def test_cli_exit_codes_and_json(tmp_path, capsys):
    good = const(3600, 5, 1000, 4.0, 1000, 125)
    code, out = run_cli(tmp_path, good, ['--preset', 'tp4056', '--on', 'stab', '--off', 'cut,idle'], capsys)
    assert code == 0 and 'VEREDICTO: PASS' in out and 'Panel' in out
    code, _ = run_cli(tmp_path, good, ['--eff-min', '95', '--on', 'eff'], capsys)
    assert code == 1
    code, _ = run_cli(tmp_path, good, ['--preset', 'cn3791'], capsys)   # sin llegar al corte ni reposo: inconcluso
    assert code == 3
    code, out = run_cli(tmp_path, good, ['--on', 'eff', '--json'], capsys)
    assert json.loads(out)['verdict'] == 'PASS'
    assert A.main([str(tmp_path / 'no_existe.csv')]) == 2


@NEEDS_NODE
def test_efficiency_ignores_intervals_where_battery_helps():
    sun = const(3600, 5, 1000, 4.0, 1000, 0)                       # panel 5 W, batería recibe 4 W: 80 %
    night = [sample(3600 + k, 5, 8, 4.0, -500, 750) for k in range(3600)]   # panel 40 mW; la batería alimenta 3 W de carga
    r = compare_with_interface(sun + night, dict(eff=True), {})
    assert r['stats']['eta'] == pytest.approx(80.0)
    cloud = [sample(k, 5, 100, 4.0, -300, 400) for k in range(3600)]        # siempre ayuda la batería: sin dato
    r = compare_with_interface(cloud, dict(eff=True), {})
    assert r['stats']['eta'] is None and res(r, 'eff') == 'inc'
