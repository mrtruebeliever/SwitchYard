#!/usr/bin/env python3
"""How hard is every level at different speeds? tools/tune.py [level ..]: gap% x (slowest reaction in ms that still gets
3 stars, hearts a casual player loses x 100), the worst of both watches. The chosen gap% is 'pace' in levels.py."""
import subprocess, sys, os, tempfile
from concurrent.futures import ThreadPoolExecutor
from levels import LEVELS
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = tempfile.mkdtemp()
for k, d in enumerate(('-DPBL_RECT', '-DPBL_ROUND')): subprocess.run(['gcc', '-O2', d, '-I' + R + '/src/c', R + '/tools/sim.c', R + '/src/c/rail.c', '-o', f'{T}/s{k}'], check=True)
def one(a):
    l, g, sp = a; r = [list(map(int, subprocess.run([f'{T}/s{k}', str(l), str(g), str(sp)], capture_output=True, text=True).stdout.split())) for k in (0, 1)]
    return min(r[0][0], r[1][0]), max(r[0][1], r[1][1])
def table(levels, gaps):
    jobs = [(l, g, LEVELS[l - 1]['speed']) for l in levels for g in gaps]
    with ThreadPoolExecutor(8) as ex: return dict(zip([(j[0], j[1]) for j in jobs], ex.map(one, jobs)))
if __name__ == '__main__':
    ls = [int(a) for a in sys.argv[1:]] or range(1, 25); gaps = range(int(os.environ.get('LOW', 70)), int(os.environ.get('LOW', 70)) + 101, 10); t = table(ls, gaps)
    print('level ' + ''.join('%10d' % g for g in gaps))
    for l in ls: print('%5d ' % l + ''.join('%6d/%-3d' % t[l, g] for g in gaps))
