"""Puts trees, houses and so on around the tracks, never on them."""
import random, math
from functools import lru_cache
import worlds
from plan import SIZE

@lru_cache(None)
def stuff(w): return [f() for f, _ in worlds.THINGS[w]]
@lru_cache(None)
def wet(w, plat):
    c = worlds.BGS[w](plat); m = c.a & False
    for k in worlds.WATER[w]: m |= (c.im == k).all(-1)
    if w: d, half = worlds.band(c, plat); m |= (d < half + (3 if w == 3 else 0)) & (c.Y > worlds.HORIZON[plat])
    return m

def fill(pts, boxes, w, plat, flip, seed, extra=1.0):
    W, H = SIZE[plat]; R = random.Random(seed); out = []; taken = list(boxes); water = wet(w, plat); z = worlds.HORIZON[plat]
    order = [(k, n) for k, (_, n) in enumerate(worlds.THINGS[w])]
    if R.random() < .5: order[0], order[1] = order[1], order[0]
    for k, n in order:
        c = stuff(w)[k]; name = worlds.THINGS[w][k][0].__name__; n = round(n * extra) or 1
        for _ in range(n):
            for _ in range(160):
                x, y = R.randrange(4, W - 4), R.randrange(z + 10 + c.h // 3, H + 4); b = (x - c.w / 2, y - c.h, x + c.w / 2, y)
                if any(b[0] - 7 < px < b[2] + 7 and b[1] - 5 < py < b[3] + 9 for px, py in pts): continue
                if any(b[0] < q[2] and b[2] > q[0] and b[1] < q[3] and b[3] > q[1] for q in taken): continue
                if plat and max(math.hypot(b[i] - 130, b[j] - 130) for i in (0, 2) for j in (1, 3)) > 141: continue
                q = [water[min(H - 1, max(0, int(b[3] - 2 - d)))][min(W - 1, max(0, (W - 1 - int(v)) if flip else int(v)))] for v in (b[0], x, b[2]) for d in (0, 8)]
                if (name == 'boat' and not all(q)) or (name != 'boat' and any(q)): continue
                out.append((k, x, min(y, 2 * 255))); m = -5 if c.w > 14 else 0; taken.append((b[0] - m, b[1] + c.h * .3, b[2] + m, b[3] + 2)); break
    return sorted(out, key=lambda t: t[2])

def place(p, seed):
    B = [(p.pos[n][0] - 26, p.pos[n][1] - 40, p.pos[n][0] + 26, p.pos[n][1] + 13) for n in p.stations] + [(p.pos[n][0] - 30, p.pos[n][1] - 36, p.pos[n][0] + 30, p.pos[n][1] + 14) for n in p.tunnels]
    B += [(x - 11, y - 11, x + 11, y + 11) for x, y in p.badges]
    return fill(p.all_pts(), B, p.lv['world'], p.plat, p.lv.get('flip', 0), seed * 7 + p.plat)
def place_map(pts, stops, w, plat): return fill(pts, [(x - 20, y - 22, x + 20, y + 22) for x, y in stops], w, plat, 0, 99 + w)
