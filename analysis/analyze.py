#!/usr/bin/env python3
"""Análisis offline de un CSV del kit: Wh/Ah por canal, eficiencia y veredicto PASS/FAIL/INCONCLUSO.

Reproduce validate() de firmware/src/page.h (mismos criterios y mismas unidades), de modo que el
veredicto del script y el de la interfaz coinciden. test_analyze.py lo comprueba contra el JS real.

Uso:
    python3 analysis/analyze.py solar.csv --preset cn3791
    python3 analysis/analyze.py solar.csv --preset panel --voc 6.5 --pnom 3 --irr
    python3 analysis/analyze.py solar.csv --preset cn3791 --json

Entrada: el CSV que descarga la interfaz o las filas de /api/readings.txt concatenadas. Las líneas
`# ...` son comentarios (se lee `shunt_ohm`) y las cabeceras repetidas se ignoran. Una fila con algún
`*_st` distinto de `ok` se descarta y se cuenta como evento de estabilidad (SPEC). Si el CSV no trae columnas
`*_st`, la estabilidad queda inconclusa (salvo que haya huecos, que ya la hacen fallar).

Código de salida: 0 PASS, 1 FAIL, 3 INCONCLUSO (2 queda para errores de uso, como en argparse).
"""
import argparse
import csv
import json
import sys

CH = ('panel', 'bat', 'load')
NAME = {'panel': 'Panel', 'bat': 'Batería', 'load': 'Carga'}
GAP_S = 5.0  # un hueco mayor no se integra y cuenta como evento (SPEC)

CRIT0 = dict(eff=False, eff_mode='abs', eff_min=85.0, eff_k=0.9, cut=False, cut_v=4.2, cut_tol=0.05,
             idle=False, idle_ma=2.0, stab=False, pmax=False, p_pct=70.0, voc=False, voc_tol=10.0)
PRESETS = {
    'cn3791': dict(eff=True, eff_mode='abs', eff_min=85.0, cut=True, idle=True, stab=True),
    'tp4056': dict(eff=True, eff_mode='lin', eff_k=0.9, cut=True, idle=True, stab=True),
    'panel': dict(pmax=True, voc=True, stab=True),
    'custom': {},
}
FLAGS = ('eff', 'cut', 'idle', 'stab', 'pmax', 'voc')


def parse_csv(text):
    """Devuelve (filas, meta, descartadas). Cada fila: {'t': s, 'panel': {'v','i','p'}, 'bat': ..., 'load': ...}."""
    meta, rows, dropped, header = {}, [], 0, None
    for no, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line:
            continue
        if line.startswith('#'):
            for kv in line.lstrip('# ').split(','):
                if '=' in kv:
                    k, v = kv.split('=', 1)
                    meta[k.strip()] = v.strip()
            continue
        cells = next(csv.reader([line]))
        if cells[0] == 't_ms':
            if header is None:
                header = {name: j for j, name in enumerate(cells)}
                need = ['t_ms'] + [f'{k}_{f}' for k in CH for f in ('v', 'ma', 'mw')]
                missing = [n for n in need if n not in header]
                if missing:
                    raise ValueError(f'faltan columnas en la cabecera: {", ".join(missing)}')
            continue  # cabecera repetida (varias lecturas de /api/readings.txt concatenadas)
        if header is None:
            raise ValueError(f'línea {no}: datos antes de la cabecera')
        try:
            row = {'t': float(cells[header['t_ms']]) / 1000}
            for k in CH:
                row[k] = {'v': float(cells[header[f'{k}_v']]), 'i': float(cells[header[f'{k}_ma']]),
                          'p': float(cells[header[f'{k}_mw']])}
        except (ValueError, IndexError):
            raise ValueError(f'línea {no}: fila no válida: {line[:60]}') from None
        if any(f'{k}_st' in header and cells[header[f'{k}_st']].strip() != 'ok' for k in CH):
            dropped += 1
            continue
        rows.append(row)
    if header is None:
        raise ValueError('el CSV no tiene cabecera (t_ms,panel_v,…)')
    # sin columnas *_st no se sabe si hubo lecturas fuera de rango: descartadas = None
    return rows, meta, dropped if any(f'{k}_st' in header for k in CH) else None


def solo(s):
    """Todo lo que sale viene del panel (misma regla que solo() en page.h)."""
    return s['panel']['p'] > 50 and s['bat']['i'] >= -2


def analyze(rows, crit, panel=None, irr=False, dropped=0):
    """rows: salida de parse_csv. crit: criterios (ver CRIT0). panel: {'voc','vmp','imp','pnom'} (V, V, mA, W)."""
    c = {**CRIT0, **crit}
    P = panel or {}
    en = {k: dict(wh=0.0, ah=0.0, peak_mw=0.0) for k in CH}
    wp = wchg = wl = dur = gap_s = 0.0          # wp, wchg, wl en mWh
    ep = eo = 0.0                               # panel y salida solo en tramos sin aporte de la batería
    gaps = rn = in_ = 0
    rs = isum = 0.0
    vb, pmax, voc = -1.0, 0.0, 0.0
    for n, s in enumerate(rows):
        pa, bt, ld = s['panel'], s['bat'], s['load']
        vb = max(vb, bt['v'])
        pmax = max(pmax, pa['p'])
        if abs(pa['i']) < 2 and pa['v'] > voc:
            voc = pa['v']
        if pa['v'] < 0.5:
            isum += abs(bt['i'])
            in_ += 1
        if solo(s) and pa['v'] > 0:
            rs += bt['v'] / pa['v']
            rn += 1
        for k in CH:
            en[k]['peak_mw'] = max(en[k]['peak_mw'], s[k]['p'])
        if n == 0:
            continue
        q = rows[n - 1]
        dt = s['t'] - q['t']
        if dt < 0 or dt > GAP_S:   # hueco o reinicio de la placa (t_ms vuelve a 0)
            gaps += 1
            gap_s += max(dt, 0.0)
            continue
        dur += dt
        wp += (pa['p'] + q['panel']['p']) / 2 * dt / 3600
        if solo(s) and solo(q):
            ep += (pa['p'] + q['panel']['p']) / 2 * dt / 3600
            eo += (max(bt['p'], 0) + max(q['bat']['p'], 0) + ld['p'] + q['load']['p']) / 2 * dt / 3600
        wl += (ld['p'] + q['load']['p']) / 2 * dt / 3600
        wchg += (max(bt['p'], 0) + max(q['bat']['p'], 0)) / 2 * dt / 3600
        for k in CH:
            en[k]['wh'] += (s[k]['p'] + q[k]['p']) / 2 * dt / 3.6e6
            en[k]['ah'] += (s[k]['i'] + q[k]['i']) / 2 * dt / 3.6e6
    eta = eo / ep * 100 if ep > 0 else None

    out = []

    def add(id_, label, measured, limit, res, note=''):
        out.append(dict(id=id_, label=label, measured=measured, limit=limit, res=res, note=note))

    if c['eff']:
        label = 'Eficiencia del controlador'
        if ep < 200:
            add('eff', label, '--' if eta is None else f'{eta:.1f} %', '≥ 0,2 Wh de panel', 'inc',
                f'Solo {ep / 1000:.3f} Wh de panel sin ayuda de la batería; faltan datos')
        elif c['eff_mode'] == 'lin':
            if not rn:
                add('eff', label, f'{eta:.1f} %', '--', 'inc', 'Sin muestras con panel activo')
            else:
                lim = c['eff_k'] * rs / rn * 100
                add('eff', label, f'{eta:.1f} %', f'≥ {lim:.1f} % (lineal)', 'pass' if eta >= lim else 'fail')
        else:
            add('eff', label, f'{eta:.1f} %', f'≥ {c["eff_min"]:g} %', 'pass' if eta >= c['eff_min'] else 'fail')
    if c['cut']:
        v, t = c['cut_v'], c['cut_tol']
        label, lim = 'Tensión de corte de la batería', f'{v:g} ± {t:g} V'
        if vb < v - t:
            add('cut', label, '--' if vb < 0 else f'{vb:.3f} V', lim, 'inc', 'La batería no llegó al corte')
        else:
            add('cut', label, f'{vb:.3f} V', lim, 'pass' if vb <= v + t else 'fail')
    if c['idle']:
        lim = f'≤ {c["idle_ma"]:g} mA'
        if in_ < 10:
            add('idle', 'Corriente de reposo', '--', lim, 'inc', 'Hacen falta 10 muestras con panel a 0 V')
        else:
            m = isum / in_
            add('idle', 'Corriente de reposo', f'{m:.2f} mA', lim, 'pass' if m <= c['idle_ma'] else 'fail')
    if c['stab']:
        bad = (dropped or 0) + gaps
        if dur < 60:
            add('stab', 'Estabilidad', f'{round(dur)} s de datos', '≥ 60 s, 0 eventos', 'inc', 'Falta duración')
        elif dropped is None and not bad:
            add('stab', 'Estabilidad', 'sin estado', '0 eventos', 'inc',
                'El CSV no trae el estado de las lecturas: estabilidad no verificable')
        else:
            add('stab', 'Estabilidad', f'{bad} eventos', '0 eventos', 'pass' if bad == 0 else 'fail')
    pn = P.get('pnom') * 1000 if P.get('pnom') is not None else (
        P['vmp'] * P['imp'] if P.get('vmp') is not None and P.get('imp') is not None else None)
    if c['pmax']:
        label = 'Potencia máxima del panel'
        if not pn:
            add('pmax', label, f'{pmax:.0f} mW', '--', 'inc', 'Falta la potencia nominal (o Vmp e Imp)')
        elif not irr:
            add('pmax', label, f'{pmax:.0f} mW', f'≥ {c["p_pct"]:g} % de {pn:.0f} mW', 'inc',
                'Indica que mides con sol fuerte (--irr)')
        else:
            pct = pmax / pn * 100
            add('pmax', label, f'{pmax:.0f} mW ({pct:.0f} %)', f'≥ {c["p_pct"]:g} % de {pn:.0f} mW',
                'pass' if pct >= c['p_pct'] else 'fail')
    if c['voc']:
        label = 'Tensión en vacío'
        if P.get('voc') is None:
            add('voc', label, f'{voc:.2f} V', '--', 'inc', 'Falta Voc de la placa')
        elif voc < 0.5:
            add('voc', label, '--', f'± {c["voc_tol"]:g} % de {P["voc"]:g} V', 'inc',
                'No hay lecturas con el panel casi sin corriente')
        else:
            e = (voc - P['voc']) / P['voc'] * 100
            add('voc', label, f'{voc:.2f} V ({e:+.1f} %)', f'± {c["voc_tol"]:g} % de {P["voc"]:g} V',
                'pass' if abs(e) <= c['voc_tol'] else 'fail')

    verdict = ('INCONCLUSO' if not out else 'FAIL' if any(r['res'] == 'fail' for r in out)
               else 'INCONCLUSO' if any(r['res'] == 'inc' for r in out) else 'PASS')
    return dict(verdict=verdict, rows=out, energy=en,
                stats=dict(wp=wp, wchg=wchg, wl=wl, dur=dur, eta=eta, pmax=pmax, voc=voc, vb=vb,
                           gaps=gaps, gap_s=gap_s, dropped=dropped or 0, n=len(rows)))


def report(res, meta, path):
    s = res['stats']
    shunt = meta.get('shunt_ohm', '?')
    lines = [f'{path} · {s["n"]} filas válidas, {s["dropped"]} descartadas · {s["dur"]:.0f} s integrados · '
             f'shunt {shunt} Ω' + (f' · fw {meta["fw"]}' if 'fw' in meta else ''), '',
             f'{"Canal":<10}{"Wh":>10}{"Ah":>10}{"Pico mW":>10}']
    for k in CH:
        e = res['energy'][k]
        lines.append(f'{NAME[k]:<10}{e["wh"]:>10.4f}{e["ah"]:>10.4f}{e["peak_mw"]:>10.1f}')
    eta = '--' if s['eta'] is None else f'{s["eta"]:.1f} %'
    lines += ['', f'Eficiencia acumulada η_ctrl: {eta}' + (f' · huecos: {s["gaps"]} ({s["gap_s"]:.0f} s sin integrar)' if s['gaps'] else ''),
              '', f'VEREDICTO: {res["verdict"]}']
    mark = {'pass': 'PASS', 'fail': 'FAIL', 'inc': 'INCONCLUSO'}
    for r in res['rows']:
        lines.append(f'  [{mark[r["res"]]:>10}] {r["label"]}: {r["measured"]} (límite {r["limit"]})' + (f' — {r["note"]}' if r['note'] else ''))
    return '\n'.join(lines)


def build_parser():
    p = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    p.add_argument('csv', help='CSV del kit')
    p.add_argument('--preset', choices=sorted(PRESETS), default='custom')
    p.add_argument('--on', default='', help=f'criterios a activar, separados por comas ({", ".join(FLAGS)})')
    p.add_argument('--off', default='', help='criterios a desactivar')
    p.add_argument('--eff-mode', choices=('abs', 'lin'))
    p.add_argument('--eff-min', type=float)
    p.add_argument('--eff-k', type=float)
    p.add_argument('--cut-v', type=float)
    p.add_argument('--cut-tol', type=float)
    p.add_argument('--idle-ma', type=float)
    p.add_argument('--p-pct', type=float)
    p.add_argument('--voc-tol', type=float)
    p.add_argument('--voc', type=float, help='Voc de la placa (V)')
    p.add_argument('--vmp', type=float, help='Vmp (V)')
    p.add_argument('--imp', type=float, help='Imp (mA)')
    p.add_argument('--pnom', type=float, help='potencia nominal (W)')
    p.add_argument('--irr', action='store_true', help='mides con sol fuerte (≥ 800 W/m²) o con celda de referencia')
    p.add_argument('--json', action='store_true', help='salida JSON en lugar de texto')
    return p


def main(argv=None, out=None):
    out = out or sys.stdout
    a = build_parser().parse_args(argv)
    crit = dict(PRESETS[a.preset])
    for name, val in (('on', True), ('off', False)):
        for f in filter(None, getattr(a, name).split(',')):
            if f not in FLAGS:
                build_parser().error(f'criterio desconocido: {f} (usa {", ".join(FLAGS)})')
            crit[f] = val
    for k in ('eff_mode', 'eff_min', 'eff_k', 'cut_v', 'cut_tol', 'idle_ma', 'p_pct', 'voc_tol'):
        if getattr(a, k) is not None:
            crit[k] = getattr(a, k)
    panel = {k: getattr(a, k) for k in ('voc', 'vmp', 'imp', 'pnom') if getattr(a, k) is not None}
    try:
        with open(a.csv, encoding='utf-8') as f:
            rows, meta, dropped = parse_csv(f.read())
    except (OSError, ValueError) as e:
        print(f'error: {e}', file=sys.stderr)
        return 2
    res = analyze(rows, crit, panel, a.irr, dropped)
    print(json.dumps(res, ensure_ascii=False, indent=1) if a.json else report(res, meta, a.csv), file=out)
    return {'PASS': 0, 'FAIL': 1, 'INCONCLUSO': 3}[res['verdict']]


if __name__ == '__main__':
    sys.exit(main())
