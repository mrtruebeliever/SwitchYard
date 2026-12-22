#!/usr/bin/env python3
"""levels.py -> src/c/levels.h: curves, trains, badges and scenery for both watches."""
import os, random, math
from levels import LEVELS, MAPS
from plan import Plan, SIZE, KINDS, curve, to_px, sample, unit
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NEWS = ['', 'SWITCH', 'THREE', 'LONG', 'LOOP', 'TWO', 'SIGNAL', 'EXPRESS', 'GHOST']
try: from scenery import place, place_map
except ImportError: place = lambda p, k: []; place_map = lambda pts, stops, w, plat: []

def trains(lv, tunnels):
    out = []
    for tok in lv['trains'].split():
        tok, _, gap = tok.partition(':')
        if '@' in gap: gap, _, r = gap.partition('@'); tok += '@' + r
        tok, _, tun = tok.partition('@')
        ty = sum({'L': 1, 'X': 2, 'G': 4}[c] for c in tok[1:])
        assert not tun or int(tun) <= len(tunnels)
        out.append((KINDS.index(tok[0]), ty, int(tun or 1) - 1, round(float(gap or lv['gap']) * 10 * lv.get('pace', 100) / 100)))
    return out

def node_kind(n): return 'NODE_STATION + %d' % KINDS.index(n[0]) if n[0] in KINDS else 'NODE_' + dict(T='TUNNEL', J='JUNCTION', G='SIGNAL', M='MERGE', P='PASS')[n[0]]

def emit(plat):
    o = []; table = []
    for k, lv in enumerate(LEVELS):
        p = Plan(lv, plat); N = p.names; assert len(N) <= 13 and len(p.edges) <= 12
        need = sum(len(x) for x in p.pts); assert need < 550, need
        for n in N:
            if n[0] in KINDS: assert any(KINDS[t[0]] == n[0] for t in trains(lv, p.tunnels)) or lv.get('endless'), (k + 1, n, 'gets no train')
        o.append('static const NodeDef N%d[] = {%s};' % (k, ', '.join('{%s, %d, %d, %d, %d}' % ((node_kind(n), round(p.pos[n][0]), round(p.pos[n][1])) + tuple(round(v * 100) for v in unit(p.head[n]))) for n in p.order)))
        o.append('static const EdgeDef E%d[] = {%s};' % (k, ', '.join('{%d, %d, {%s}}' % (p.order.index(a), p.order.index(b), ', '.join(map(str, c))) for (a, b), c in zip(p.edges, p.curves))))
        o.append('static const TrainDef T%d[] = {%s};' % (k, ', '.join('{%d, %d, %d, %d}' % t for t in trains(lv, p.tunnels))))
        d = place(p, k); o.append('static const DecorDef D%d[] = {%s};' % (k, ', '.join('{%d, %d, %d}' % (w, x // 2, y // 2) for w, x, y in d) or '{0, 0, 0}'))
        ctl = p.ctl; cows = [1 + ['>'.join(e) for e in p.edges].index(c) for c in lv.get('cows', [])] + [0, 0]
        table.append('  {N%d, E%d, T%d, D%d, %d, %d, %d, %d, {%s}, {%s}, %d, %d, %d, %d, %d, %d, %d, {%d, %d}},' % (
            k, k, k, k, len(N), len(p.edges), len(trains(lv, p.tunnels)), len(d), ', '.join(str(p.order.index(n)) for n in ctl),
            ', '.join('{%d, %d}' % b for b in p.badges), len(ctl), lv['world'], lv.get('evening', 0), lv.get('flip', 0), lv['speed'], lv['warn'],
            NEWS.index(lv.get('new', '')), cows[0], cows[1]))
    for w, m in enumerate(MAPS):
        c = [curve(a, b, plat) for a, b in zip(m, m[1:])]
        if plat: c[0][0] -= 40; c[0][2] -= 20; c[6][6] += 40; c[6][4] += 20   # the road really leaves the round screen
        stops = [to_px(x, y, plat) for x, y, h in m[1:7]]
        d = place_map([q for e in c for q in sample(e)], stops, w, plat)
        o.append('static const DecorDef MD%d[] = {%s};' % (w, ', '.join('{%d, %d, %d}' % (k, x // 2, y // 2) for k, x, y in d) or '{0, 0, 0}'))
        table.append(('MAP', '  {{%s}, {%s}, MD%d, %d},' % (', '.join('{%d, %d, {%s}}' % (i, i + 1, ', '.join(map(str, e))) for i, e in enumerate(c)), ', '.join('{%d, %d}' % (round(x), round(y)) for x, y in stops), w, len(d))))
    lv = [t for t in table if isinstance(t, str)]; mp = [t[1] for t in table if not isinstance(t, str)]
    return '\n'.join(o) + '\nconst LevelDef LEVEL[N_LEVELS + 4] = {\n' + '\n'.join(lv) + '\n};\nconst MapDef MAP[4] = {\n' + '\n'.join(mp) + '\n};\n'

if __name__ == '__main__':
    with open(ROOT + '/src/c/levels.h', 'w') as f:
        f.write('// Made by tools/gen_levels.py from tools/levels.py: change that one instead. Only rail.c includes this.\n'
                '#ifdef PBL_ROUND\n' + emit(1) + '#else\n' + emit(0) + '#endif\n')
