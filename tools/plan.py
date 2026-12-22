"""Geometry of the track plans: nodes to pixels per watch, smooth curves, checks."""
import math
from levels import LEVELS, MAPS
EMERY, GABBRO = 0, 1
SIZE = [(200, 228), (260, 260)]
KINDS = 'cfpebx'

def to_px(x, y, plat):
    if plat == EMERY: return x, y
    u, v = (x - 100) / 88, (y - 134) / 80
    return 130 + 115 * u * math.sqrt(max(0, 1 - v * v / 2)), 141 + 98 * v * math.sqrt(max(0, 1 - u * u / 2))

def unit(d): return math.cos(math.radians(d)), math.sin(math.radians(d))

def curve(a, b, plat):
    (x0, y0), (x3, y3) = to_px(a[0], a[1], plat), to_px(b[0], b[1], plat)
    d = math.hypot(x3 - x0, y3 - y0); ch = math.degrees(math.atan2(y3 - y0, x3 - x0))
    def k(h): return d * (.35 + .27 * (abs((h - ch + 180) % 360 - 180) / 90) ** 1.5 / 2)
    ux, uy = unit(a[2]); vx, vy = unit(b[2]); k0, k1 = k(a[2]), k(b[2])
    return [round(v) for v in (x0, y0, x0 + ux * k0, y0 + uy * k0, x3 - vx * k1, y3 - vy * k1, x3, y3)]

def sample(c, step=3):
    raw = []
    for i in range(65):
        t = i / 64; u = 1 - t; w = (u ** 3, 3 * u * u * t, 3 * u * t * t, t ** 3)
        raw.append((sum(w[j] * c[2 * j] for j in range(4)), sum(w[j] * c[2 * j + 1] for j in range(4))))
    out = [raw[0]]; need = step; pos = 0
    for a, b in zip(raw, raw[1:]):
        l = math.hypot(b[0] - a[0], b[1] - a[1])
        while need <= pos + l:
            f = (need - pos) / l; out.append((a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f)); need += step
        pos += l
    return out

class Plan:
    def __init__(s, lv, plat):
        s.lv, s.plat = lv, plat; N = dict(lv['nodes'], **(lv.get('R', {}) if plat else {})); s.names = list(N); s.order = s.names; s.head = {n: N[n][2] for n in N}
        s.pos = {n: to_px(N[n][0], N[n][1], plat) for n in N}
        s.edges = [e.split('>') for e in lv['edges'].split()]
        s.curves = [curve(N[a], N[b], plat) for a, b in s.edges]; s.pts = [sample(c) for c in s.curves]
        s.ctl = sorted((n for n in N if n[0] in 'JG'), key=lambda n: s.pos[n][1])
        s.tunnels = sorted(n for n in N if n[0] == 'T'); s.stations = [n for n in N if n[0] in KINDS]
        s.crossings = []
        for i in range(len(s.pts)):
            for j in range(i + 1, len(s.pts)):
                if set(s.edges[i]) & set(s.edges[j]): continue
                best = min((math.dist(p, q), a, b) for a, p in enumerate(s.pts[i]) for b, q in enumerate(s.pts[j]))
                if best[0] < 2.2: s.crossings.append((i, best[1], j, best[2]))
        s.badges = [s.badge(n) for n in s.ctl]
    def all_pts(s): return [p for e in s.pts for p in e]
    def badge(s, n):
        x, y = s.pos[n]; W, H = SIZE[s.plat]; best = None
        for r in (17, 19, 21, 24):
            for a in range(0, 360, 15):
                bx, by = x + r * math.cos(math.radians(a)), y + r * math.sin(math.radians(a))
                d = min(math.dist(p, (bx, by)) for p in s.all_pts())
                ds = min(math.hypot(max(0, abs(s.pos[m][0] - bx) - 24), max(0, abs(s.pos[m][1] - 10 - by) - 24)) for m in s.stations + s.tunnels)
                if bx < 12 or bx > W - 12 or by > H - 12 or (s.plat and math.hypot(bx - 130, by - 130) > 117): continue
                v = min(d, 16) + min(ds, 10) - r * .3
                if best is None or v > best[0]: best = (v, bx, by)
        return round(best[1]), round(best[2])
    def check(s):
        W, H = SIZE[s.plat]; out = []; bad = out.append; sh = set
        for i in range(len(s.pts)):
            for a in range(1, len(s.pts[i]) - 1):
                p, q, r = s.pts[i][a - 1:a + 2]; t = abs((math.atan2(r[1] - q[1], r[0] - q[0]) - math.atan2(q[1] - p[1], q[0] - p[0]) + math.pi) % (2 * math.pi) - math.pi)
                if t > 3 / 13: bad(f'{"%s>%s" % tuple(s.edges[i])} tight, radius {3 / t:.0f}'); break
            for j in range(i + 1, len(s.pts)):
                if set(s.edges[i]) & set(s.edges[j]): continue
                if any(c[0] == i and c[2] == j for c in s.crossings): continue
                d = min(math.dist(p, q) for p in s.pts[i] for q in s.pts[j])
                if d < 17: bad(f'{s.edges[i]} {s.edges[j]} only {d:.0f} apart')
        for n in s.stations + s.tunnels:
            x, y = s.pos[n]
            for i, e in enumerate(s.edges):
                if n in e: continue
                if any(abs(px - x) < 25 and -36 < py - y < 15 for px, py in s.pts[i]): bad(f'track {e[0]}>{e[1]} under {n}')
            for m in s.stations + s.tunnels:
                if m > n and abs(s.pos[m][0] - x) < 44 and abs(s.pos[m][1] - y) < 40: bad(f'{n} and {m} overlap ({abs(s.pos[m][1] - y):.0f})')
            if n in s.stations:
                if y < 52 or y > H - 12: bad(f'{n} height {y:.0f}')
                if s.plat == EMERY and not 24 <= x <= W - 24: bad(f'{n} x {x:.0f}')
                if s.plat == GABBRO:
                    for cx, cy in ((x - 20, y + 8), (x + 20, y + 8), (x - 17, y - 24), (x + 17, y - 24)):
                        if math.hypot(cx - 130, cy - 130) > 133: bad(f'{n} outside the circle ({math.hypot(cx - 130, cy - 130):.0f})'); break
        for a, b in zip(s.ctl, s.ctl[1:]):
            if s.pos[b][1] - s.pos[a][1] < 24: bad(f'{a} {b} nearly the same height')
        for n in s.ctl:
            if s.pos[n][0] < 52: bad(f'{n} too far left')
        for c in s.crossings:
            if not any(s.edges[i][0][0] == 'G' for i in (c[0], c[2])): bad(f'crossing without signal {s.edges[c[0]]} {s.edges[c[2]]}')
        return out

def preview(path):
    from PIL import Image, ImageDraw
    COL = dict(c='#ff0', f='#0a0', p='#f8c', e='#28f', b='#a0f', x='#f80')
    im = Image.new('RGB', (9 * 266, 3 * 234 + 3 * 266), '#444'); d = ImageDraw.Draw(im)
    for plat in (0, 1):
        for k, lv in enumerate(LEVELS):
            p = Plan(lv, plat); ox, oy = k % 9 * 266, k // 9 * (SIZE[plat][1] + 6) + plat * 3 * 234; W, H = SIZE[plat]
            (d.ellipse if plat else d.rectangle)([ox, oy, ox + W, oy + H], fill='#7b5')
            for e in p.pts: d.line([(ox + x, oy + y) for x, y in e], fill='#421', width=7)
            for n in p.stations:
                x, y = p.pos[n]; d.rectangle([ox + x - 22, oy + y - 30, ox + x + 22, oy + y + 10], outline='#000', fill=COL[n[0]]); d.text((ox + x, oy + y - 10), n, fill='#000')
            for n in p.tunnels: x, y = p.pos[n]; d.ellipse([ox + x - 24, oy + y - 26, ox + x + 24, oy + y + 12], fill='#666')
            for n, b in zip(p.ctl, p.badges):
                x, y = p.pos[n]; d.ellipse([ox + x - 4, oy + y - 4, ox + x + 4, oy + y + 4], fill='#f00' if n[0] == 'G' else '#fff')
                d.ellipse([ox + b[0] - 8, oy + b[1] - 8, ox + b[0] + 8, oy + b[1] + 8], fill='#fff', outline='#000'); d.text((ox + b[0] - 5, oy + b[1] - 5), n, fill='#000')
            for c in p.crossings: x, y = p.pts[c[0]][c[1]]; d.ellipse([ox + x - 6, oy + y - 6, ox + x + 6, oy + y + 6], outline='#f0f', width=2)
            d.text((ox + W // 2, oy + 6), str(k + 1), fill='#fff')
            for m in p.check(): print(f'level {k + 1} {"round" if plat else "emery"}: {m}')
    im.save(path)
if __name__ == '__main__':
    import sys; preview(sys.argv[1])
