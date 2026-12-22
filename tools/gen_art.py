#!/usr/bin/env python3
"""Draws every picture of the game into resources/images and writes src/c/art.h and the list in package.json."""
import json, os, sys, warnings
warnings.filterwarnings('ignore')
import numpy as np
import sprites, worlds, trains3d as t3
from art import *
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = ROOT + '/resources/images/'
# what the rails are made of in each world: gravel, its edge, sleepers, rail, shine on the rail, bridge planks, bridge beams, shadow on the water
TRACK = [[(3, 2, 1), (2, 1, 0), (2, 1, 0), (0, 0, 0), (2, 2, 2), (3, 2, 1), (2, 1, 0), (0, 1, 3)],
         [(2, 2, 2), (2, 1, 0), (2, 1, 0), (0, 0, 0), (3, 3, 3), (3, 2, 1), (2, 1, 0), (0, 1, 3)],
         [(2, 2, 3), (0, 1, 2), (2, 1, 0), (0, 0, 0), (1, 1, 1), (3, 2, 1), (2, 1, 0), (0, 1, 2)],
         [(1, 1, 1), (0, 0, 0), (0, 0, 0), (2, 1, 2), (3, 3, 3), (2, 1, 2), (1, 0, 2), (0, 0, 1)]]
HILL = [[(2, 3, 1), (0, 2, 0), (0, 1, 0)], [(3, 3, 2), (3, 2, 1), (2, 1, 0)], [(3, 3, 3), (2, 3, 3), (1, 2, 3)], [(2, 1, 2), (1, 0, 2), (0, 0, 1)]]
# the same place at sunset
EVENING = [{(1, 2, 3): (3, 1, 1), (2, 3, 3): (3, 2, 1), (2, 3, 1): (3, 2, 0), (1, 2, 0): (2, 1, 0), (0, 2, 0): (1, 1, 0), (0, 1, 0): (1, 0, 0), (3, 3, 3): (3, 3, 2), (3, 2, 1): (3, 2, 1), (2, 1, 0): (1, 0, 0), (0, 1, 3): (2, 0, 1)},
           {(0, 2, 3): (2, 1, 2), (1, 3, 3): (3, 2, 1), (0, 1, 3): (1, 0, 2), (3, 3, 2): (3, 2, 1), (3, 2, 1): (2, 1, 1), (3, 3, 3): (3, 3, 2), (2, 2, 2): (2, 1, 1), (2, 1, 0): (1, 0, 0), (0, 2, 0): (1, 1, 0)},
           {(1, 2, 3): (2, 1, 3), (2, 3, 3): (3, 2, 3), (0, 1, 2): (1, 0, 2), (2, 2, 3): (2, 1, 2), (0, 2, 1): (0, 1, 1), (0, 1, 1): (0, 0, 1)}, {}]
def argb(c): return '0x%02X' % (0xC0 | c[0] << 4 | c[1] << 2 | c[2])

def main():
    media = [dict(type='bitmap', name='IMAGE_MENU_ICON', file='images/menu_icon.png', menuIcon=True)]
    def save(c, name, keep=(), res=None, listed=True):
        c.save(OUT + name + '.png', keep=keep)
        if listed: media.append(dict(type='bitmap', name=(res or name).upper(), file='images/%s.png' % (res or name)))
    h = ['// Made by tools/gen_art.py.', '#pragma once', 'typedef struct { uint8_t x, y, w, h; } Cell;']
    keys = (t3.LIGHT, t3.MID, t3.DARK)
    save(t3.sheet(t3.ENGINE, range(-8, 9), 34, 42, 7, 6), 'engine', keys); save(t3.sheet(t3.EXPRESS, range(-8, 9), 34, 42, 7, 6), 'express', keys); save(t3.sheet(t3.WAGON, range(-8, 1), 28, 34, 4, 5), 'wagon', keys)
    save(sprites.animals(), 'animals', [(0, 0, 0)]); save(sprites.station(), 'station', keys); save(sprites.cows(), 'cow'); save(sprites.logo(), 'logo'); save(sprites.owl(), 'owl')
    t = Canvas(116, 46, clear=True); t.paste(sprites.hill(0), 0, 0); t.paste(sprites.hill(1), 58, 0); save(t, 'hill', keys)
    for w in range(4):
        s, R = worlds.sheet(w); sc = {tuple(v) for v in s.im[s.a].tolist()}
        for p, suf in ((0, '~emery'), (1, '~gabbro')):
            c = worlds.BGS[w](p); cols = {tuple(v) for v in c.im.reshape(-1, 3).tolist()} | sc | set(TRACK[w]); assert len(cols) <= 16, (w, len(cols), sorted(cols))
            y = c.h - 1; x0 = c.w // 2 - 8                                  # every colour must occur in the picture; the game wipes this row
            for i, k in enumerate(sorted(cols)): c.im[y, x0 + i] = k
            save(c, 'world%d%s' % (w, suf), res='world%d' % w, listed=p == 0)
        save(s, 'things%d' % w)
        h.append('static const Cell THING%d[] = {%s};' % (w, ', '.join('{%d, %d, %d, %d}' % r for r in R)))
    h.append('static const uint8_t TRACK[4][8] = {%s};' % ', '.join('{%s}' % ', '.join(map(argb, t)) for t in TRACK))
    h.append('static const uint8_t HILL[4][3] = {%s};' % ', '.join('{%s}' % ', '.join(map(argb, t)) for t in HILL))
    h.append('static const uint8_t WATER[4][3] = {%s};' % ', '.join('{%s}' % ', '.join((list(map(argb, t)) + ['0', '0', '0'])[:3]) for t in worlds.WATER))
    h.append('static const uint8_t EVENING[3][12][2] = {%s};' % ',\n  '.join('{%s}' % ', '.join('{%s, %s}' % (argb(a), argb(b)) for a, b in e.items()) for e in EVENING[:3]))
    open(ROOT + '/src/c/art.h', 'w').write('\n'.join(h) + '\n')
    j = json.load(open(ROOT + '/package.json')); j['pebble']['resources']['media'] = media; json.dump(j, open(ROOT + '/package.json', 'w'), indent=2)
    print(sum(os.path.getsize(OUT + f) for f in os.listdir(OUT)), 'bytes in resources/images (both watches)')
if __name__ == '__main__': main()
