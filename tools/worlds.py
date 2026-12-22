"""The four worlds: a background with a horizon, and what stands around in it (same 16 colours)."""
import numpy as np
from art import *
K, W, G1, G2 = (0, 0, 0), (3, 3, 3), (1, 1, 1), (2, 2, 2)
SIZE = [(200, 228), (260, 260)]
HORIZON = [38, 50]
WATER = [[], [(0, 2, 3), (1, 3, 3), (0, 1, 3)], [(1, 2, 3), (0, 1, 2)], [(0, 1, 2), (0, 1, 1)]]   # bridges are built over these

def noise(w, h, cell, seed):                                     # smooth bumps, 0..1
    r = np.random.default_rng(seed); g = r.random((h // cell + 3, w // cell + 3)); y, x = np.mgrid[0:h, 0:w] / cell
    i, j = y.astype(int), x.astype(int); f, e = y - i, x - j; f, e = f * f * (3 - 2 * f), e * e * (3 - 2 * e)
    return (g[i, j] * (1 - e) + g[i, j + 1] * e) * (1 - f) + (g[i + 1, j] * (1 - e) + g[i + 1, j + 1] * e) * f
def ridge(w, base, amp, waves, seed):
    r = np.random.default_rng(seed); x = np.arange(w); return base - sum(amp / (k + 1) * np.sin(x * waves * (k + 1.3) / w * 6.28 + r.random() * 6.28) for k in range(3))
def cloud(c, x, y, s, a=W, b=(2, 3, 3)):
    for dx, dy, r in ((-9, 1, 5), (-2, -3, 7), (6, -1, 6), (12, 2, 4)): c.disc(x + dx * s, y + dy * s + 1.5, r * s, b)
    for dx, dy, r in ((-9, 1, 5), (-2, -3, 7), (6, -1, 6), (12, 2, 4)): c.disc(x + dx * s, y + dy * s, r * s - .6, a)
    c.rect(x - 13 * s, y + 4 * s, 28 * s, 3 * s, b)
def band(c, plat):                                               # winding water from the horizon to the bottom edge
    w, h = c.w, c.h; f = (c.Y - HORIZON[plat]) / (h - HORIZON[plat]); mid = w * .53 + np.sin(f * 4.6 + .6) * w * .07; return np.abs(c.X - mid), w * .085 + f * w * .03

def meadow(plat):
    w, h = SIZE[plat]; z = HORIZON[plat]; c = Canvas(w, h); L, M, D, T = (2, 3, 1), (1, 2, 0), (0, 2, 0), (0, 1, 0)
    c.shade(c.Y / z, (1, 2, 3), (2, 3, 3), (2, 3, 3)); cloud(c, w * .2, z * .42, .9); cloud(c, w * .8, z * .36, 1.1)
    far, near = ridge(w, z - 9, 5, 1.6, 3), ridge(w, z - 1, 4, 1.1, 8)
    c.put(c.Y >= far[None], D); c.mix((c.Y >= far[None]) & (c.Y < far[None] + 3), 1, L); c.put(c.Y >= near[None], M)
    g = c.Y >= near[None] + 0
    n = noise(w, h, 34, 5); s = np.sin((c.X * .7 + c.Y + n * 40) / 15)     # mown stripes
    c.mix(g & (s > 0), .5 * np.clip(s * 3, 0, 1), L); c.mix(g & (n > .66), np.clip((n - .66) * 3, 0, .5), D)
    c.put((c.Y >= near[None]) & (c.Y < near[None] + 2), L)
    r = np.random.default_rng(4)
    for _ in range(w * h // 420):
        x, y = r.integers(2, w - 3), r.integers(z + 6, h - 3); k = r.integers(0, 9)
        if k < 5: c.rect(x, y, 1, 2, D); c.rect(x + 2, y, 1, 2, D); c.rect(x + 1, y + 1, 1, 2, D)
        else: f = [W, (3, 3, 0), (3, 0, 0), W][k - 5]; c.rect(x - 1, y, 3, 1, f); c.rect(x, y - 1, 1, 3, f); c.rect(x, y, 1, 1, (3, 3, 0) if f != (3, 3, 0) else (3, 0, 0))
    return c

def seaside(plat):
    w, h = SIZE[plat]; z = HORIZON[plat]; c = Canvas(w, h); S, S2, B = (3, 3, 2), (3, 2, 1), (0, 2, 3)
    c.shade(c.Y / (z * .7), (0, 2, 3), (1, 3, 3), W); cloud(c, w * .24, z * .3, .9, W, (1, 3, 3)); cloud(c, w * .74, z * .24, .8, W, (1, 3, 3))
    c.put(c.Y >= z * .62, (0, 1, 3)); c.mix((c.Y >= z * .62), np.clip((c.Y - z * .62) / z * 2, 0, 1), B)
    beach = ridge(w, z + 4, 3, 1.3, 2)[None]; g = c.Y >= beach; n = noise(w, h, 30, 9)
    c.put(g, S); c.mix(g, np.clip((n - .45) * 1.6, 0, .5), S2)
    d, half = band(c, plat); half = half + (n - .5) * 9; wet = (g & (d < half)) | ((c.Y >= z * .62) & ~g)
    c.put(g & (d < half + 5), S2); c.put(g & (d < half + 2), W); c.put(wet & g, B)
    c.mix(wet & g & (d < half * .55), .5, (0, 1, 3)); edge = (c.Y >= beach - 3) & (c.Y < beach) ; c.put(edge, W)
    q = np.sin(c.X / 3.1 + np.sin(c.Y / 5) * 2) + np.sin(c.Y / 1.35); c.put(wet & (q > 1.55), (1, 3, 3))
    r = np.random.default_rng(6)
    for _ in range(w * h // 700):
        x, y = r.integers(4, w - 5), r.integers(z + 14, h - 4)
        if d[y, x] < half[y, x] + 8: continue
        if r.random() < .75: c.rect(x, y, 2, 1, S2)
        else: c.rect(x - 1, y, 3, 1, (3, 1, 0)); c.rect(x, y - 1, 1, 3, (3, 1, 0))
    return c

def snow(plat):
    w, h = SIZE[plat]; z = HORIZON[plat]; c = Canvas(w, h); A, B = (2, 3, 3), (1, 2, 3)
    c.shade(c.Y / z, B, A, W)
    r = np.random.default_rng(12)
    for x, y, s in ((.12, .30, 1.2), (.36, .12, 1.0), (.62, .30, 1.25), (.86, .08, 1.0)):     # peaks
        x, y = x * w, y * z; hh = z + 2 - y; b = hh * s
        c.poly([(x - b, z + 2), (x, y), (x + b, z + 2)], B); c.poly([(x, y), (x + b, z + 2), (x + b * .12, z + 2), (x - 2, y + hh * .5)], (0, 1, 2))
        c.poly([(x - b * .42, y + hh * .42), (x, y), (x + b * .42, y + hh * .42), (x + b * .2, y + hh * .34), (x + b * .08, y + hh * .5), (x - b * .1, y + hh * .36), (x - b * .22, y + hh * .5)], W)
    line = ridge(w, z, 3, 1.4, 5)[None]; g = c.Y >= line; n = noise(w, h, 32, 14); c.put(g, W)
    c.mix(g, np.clip((n - .4) * 1.5, 0, .6), A); s = np.sin((c.Y * 1.3 - c.X * .5 + n * 60) / 13); c.mix(g & (s > .6), (s - .6) * 1.2, (2, 2, 3))
    d, half = band(c, plat); half = half * .9 + (n - .5) * 8; ice = g & (d < half)
    c.put(g & (d < half + 4), (2, 2, 3)); c.put(g & (d < half + 2.5), B); c.put(ice, B); c.put(ice & (d > half - 2), (0, 1, 2)); c.mix(ice & (np.sin((c.X + c.Y * .8) / 6) > .7), .7, A)
    for x in range(0, w, 9):                                         # a row of little firs on the horizon
        y = line[0, x] + 1 + (x * 7 % 5); c.poly([(x - 4, y), (x, y - 9), (x + 4, y)], (0, 1, 1)); c.rect(x - 1, y - 7, 1, 2, W)
    for _ in range(w * h // 500):
        x, y = r.integers(2, w - 3), r.integers(z + 8, h - 3)
        if d[y, x] > half[y, x] + 5: c.rect(x, y, 2, 1, (2, 2, 3))
    return c

def city(plat):
    w, h = SIZE[plat]; z = HORIZON[plat]; c = Canvas(w, h); N, P = (0, 0, 1), (1, 0, 2)
    c.shade(c.Y / z, N, N, P, (2, 1, 2)); r = np.random.default_rng(3)
    for _ in range(26): c.rect(r.integers(0, w), r.integers(0, z // 2), 1, 1, W)
    c.disc(w * .84, z * .32, 7, (3, 3, 2)); c.disc(w * .84 + 3, z * .32 - 2, 6, N)
    for lay, col in ((0, P), (1, (0, 0, 2))):
        x = -4
        while x < w:
            bw = int(r.integers(9, 19)); bh = int(r.integers(8, 20)) - lay * 4; c.rect(x, z - bh, bw - 1, bh + 2, col)
            if lay == 0 and r.random() < .4: c.rect(x + bw // 2, z - bh - 5, 1, 5, col)
            for wy in range(z - bh + 2, z - 1, 3):
                for wx in range(x + 2, x + bw - 2, 3):
                    if r.random() < .5: c.rect(wx, wy, 1, 1, (3, 3, 0) if r.random() < .6 else (3, 2, 1))
            x += bw
    g = c.Y >= z; n = noise(w, h, 30, 7); c.put(g, (0, 1, 1)); c.mix(g, .5, (0, 0, 2))
    S = 44                                                            # pavements between blocks
    u, v = (c.X + c.Y * .25) % S, (c.Y - z) % 38; road = g & ((u < 9) | (v < 8)); c.put(road, (1, 1, 1)); c.put(g & ((u >= 9) & (u < 10) & (v >= 8) | (v >= 8) & (v < 9) & (u >= 9)), (2, 1, 2))
    c.put(g & (np.abs(v - 4) < .6) & (u >= 9) & (c.X % 12 < 4), (2, 1, 2))
    lawn = g & ~road & (u > 11) & (v > 10) & (n > .52); c.put(lawn, (0, 2, 1)); c.mix(lawn, .5, (0, 1, 1))
    d, half = band(c, plat); half = half * .9; wet = g & (d < half); c.put(g & (d < half + 3), (2, 1, 2)); c.put(wet, (0, 1, 2)); c.mix(wet & (d < half * .5), .5, N)
    for _ in range(h // 3):                                           # the lights of the town in the water
        y = r.integers(z + 4, h - 2); x = int(w * .53 + np.sin((y - z) / (h - z) * 4.6 + .6) * w * .07) + r.integers(-11, 12); m = c.in_rect(x, y, r.integers(2, 6), 1) & wet; c.put(m, (3, 2, 1) if r.random() < .6 else (2, 1, 2))
    return c

# ---- things to put down: name, picture; they stand on the middle of their bottom edge -------------------
def new(w, h): return Canvas(w, h, clear=True)
def ball(c, x, y, r, ry, a, b, d):                                # a leafy ball
    c.disc(x, y, r, d, ry); c.disc(x - .6, y - 1, r - 1.4, b, ry - 1.6); c.mix(c.in_disc(x - 2, y - 2.4, r * .62, ry * .6), 1, a); c.mix(c.in_disc(x - 1, y - 1.5, r * .8, ry * .8), .5, a)
def tree(): c = new(24, 30); c.rect(10, 20, 4, 9, (2, 1, 0)); ball(c, 11.5, 12, 10.6, 11, (2, 3, 1), (0, 2, 0), (0, 1, 0)); c.outline(K); return c
def bush(): c = new(20, 13); ball(c, 6, 7.5, 5.5, 4.6, (2, 3, 1), (0, 2, 0), (0, 1, 0)); ball(c, 13, 6.6, 5.8, 5.4, (2, 3, 1), (0, 2, 0), (0, 1, 0)); c.outline(K); c.rect(6, 7, 1, 1, (3, 0, 0)); c.rect(13, 5, 1, 1, (3, 0, 0)); c.rect(10, 9, 1, 1, (3, 0, 0)); return c
def pond():
    c = new(46, 24); c.disc(22.5, 11.5, 21.6, (0, 1, 0), 10.8); c.disc(22.5, 12.2, 20, (1, 2, 3), 9.4); c.disc(22.5, 13.4, 17.6, (0, 1, 3), 7.4); c.mix(c.in_disc(20, 11, 14, 5), .5, (1, 2, 3))
    for x, y in ((12, 10), (24, 8), (30, 14), (18, 16)): c.rect(x, y, 5, 1, W)
    c.disc(33, 10, 2.6, (0, 2, 0), 1.6); c.disc(14, 14, 2.6, (0, 2, 0), 1.6); c.rect(33, 9, 1, 1, W); return c
def barn():
    c = new(38, 34); c.poly([(3, 16), (3, 32), (35, 32), (35, 16), (27, 5), (11, 5)], (3, 0, 0)); c.rect(24, 16, 11, 16, (2, 1, 0)); c.rect(24, 16, 11, 16, (3, 0, 0))
    for x in range(4, 35, 4): c.rect(x, 16, 1, 16, (2, 1, 0))
    c.poly([(0, 17), (10, 4), (28, 4), (38, 17), (34, 17), (26, 7), (12, 7), (4, 17)], (2, 2, 2)); c.rect(12, 20, 14, 12, W); c.rect(14, 22, 10, 10, (2, 1, 0)); c.line(14, 22, 23, 31, 1.2, W); c.line(23, 22, 14, 31, 1.2, W); c.rect(16, 10, 6, 5, W); c.rect(17, 11, 4, 3, K); c.outline(K); return c
def mill():
    c = new(36, 44); c.poly([(12, 42), (14, 16), (22, 16), (25, 42)], W); c.poly([(20, 16), (22, 16), (25, 42), (21, 42)], (2, 2, 2)); c.disc(18, 16, 5.6, (3, 0, 0), 6); c.rect(15, 32, 6, 10, (2, 1, 0)); c.rect(16, 23, 4, 4, (1, 2, 3))
    c.outline(K)
    for a in (35, 125, 215, 305):
        t = np.radians(a); dx, dy = np.cos(t), np.sin(t); px, py = -dy * 4, dx * 4; o = (18 + dx * 4, 15 + dy * 4); e = (18 + dx * 16, 15 + dy * 16); s = new(36, 44)
        s.poly([o, e, (e[0] + px, e[1] + py), (o[0] + px, o[1] + py)], W); s.line(18, 15, e[0], e[1], 1.5, (2, 1, 0)); s.outline(K); c.paste(s, 0, 0)
    c.disc(18, 15, 1.8, (3, 3, 0)); return c
def hay(): c = new(20, 16); c.disc(9.5, 8, 8.4, (3, 2, 1), 6.6); c.mix(c.in_disc(7.5, 6, 6, 4), 1, (3, 3, 0)); c.disc(9.5, 8, 3.8, (3, 2, 1), 3); c.outline(K); c.disc(9.5, 8, 1.5, (2, 1, 0)); return c
def fence():
    c = new(30, 12); c.rect(1, 4, 28, 2, W); c.rect(1, 8, 28, 1, W)
    for x in range(2, 28, 6): c.rect(x, 1, 3, 10, W)
    c.outline(K); return c

def palm():
    c = new(32, 38)
    for i in range(24): x = 15 + (i / 24) ** 2 * -5 + 2; c.rect(x, 36 - i, 4, 1, (3, 2, 1) if i % 4 else (2, 1, 0))
    for a, l in ((200, 13), (160, 14), (250, 11), (300, 12), (20, 14), (340, 14), (100, 9)):
        t = np.radians(a); ex, ey = 14 + np.cos(t) * l, 12 + np.sin(t) * l * .55 + 4; mx, my = 14 + np.cos(t) * l * .6, 12 + np.sin(t) * l * .7 - 3
        c.poly([(13, 11), (mx, my - 1.5), (ex, ey), (mx, my + 3), (14, 14)], (0, 2, 0)); c.line(14, 12, mx, my, 1.2, (2, 3, 1))
    c.disc(13, 14, 1.8, (2, 1, 0)); c.disc(17, 14.5, 1.8, (2, 1, 0)); c.outline(K); return c
def parasol():
    c = new(28, 24); c.poly([(8, 18), (26, 18), (22, 22), (4, 22)], (3, 3, 0)); c.poly([(13, 18), (17, 18), (13, 22), (9, 22)], W); c.rect(13, 8, 2, 12, (2, 1, 0)); c.disc(13.5, 10.5, 11, (3, 0, 0), 9); c.a &= (c.Y < 11) | (c.Y > 17) | c.in_rect(13, 8, 2, 12)
    c.put(c.a & (c.Y < 11) & (np.abs(c.X - 13.5) < 4 * np.sqrt(np.clip(c.Y / 10, 0, 1))), W); c.put(c.a & (c.Y < 11) & (np.abs(c.X - 13.5) > 9 * np.sqrt(np.clip(c.Y / 10, 0, 1))), W); c.outline(K); return c
def lighthouse():
    c = new(24, 48); c.poly([(5, 46), (8, 16), (16, 16), (19, 46)], W)
    for y in (20, 32): c.put(c.a & (c.Y >= y) & (c.Y < y + 6), (3, 0, 0))
    c.put(c.a & (c.X > 14), (1, 1, 1)) if 0 else None; c.rect(7, 13, 11, 3, G1); c.rect(9, 7, 7, 6, (3, 3, 0)); c.poly([(7, 7), (12, 1), (18, 7)], (3, 0, 0)); c.rect(10, 39, 5, 7, (2, 1, 0)); c.outline(K); return c
def castle():
    c = new(26, 20); c.rect(3, 9, 20, 10, (3, 2, 1))
    for x in (2, 10, 18): c.rect(x, 5, 6, 14, (3, 2, 1)); c.rect(x, 3, 2, 2, (3, 2, 1)); c.rect(x + 4, 3, 2, 2, (3, 2, 1)); c.rect(x, 5, 2, 14, (3, 3, 2))
    c.outline(K); c.disc(13, 17, 2.5, (2, 1, 0), 4); return c
def hut():
    c = new(26, 28); c.rect(4, 11, 18, 15, W)
    for x in range(4, 22, 6): c.rect(x, 11, 3, 15, (0, 2, 3))
    c.poly([(1, 12), (13, 2), (25, 12)], (3, 0, 0)); c.rect(9, 15, 8, 11, (2, 1, 0)); c.outline(K); c.rect(14, 20, 1, 1, (3, 3, 0)); return c
def boat():
    c = new(28, 28); c.poly([(2, 19), (26, 19), (21, 26), (7, 26)], (3, 0, 0)); c.rect(3, 19, 22, 2, W); c.rect(13, 2, 2, 17, (2, 1, 0)); c.poly([(16, 3), (25, 17), (16, 17)], W); c.poly([(12, 6), (4, 17), (12, 17)], (3, 3, 0)); c.outline(K); c.rect(1, 27, 26, 1, (1, 3, 3)); return c

def fir(w=24, h=34, snow=True):
    c = new(w, h); m = w / 2 - .5; c.rect(m - 1, h - 6, 4, 5, (2, 1, 0)); n = 3; G, D = (0, 2, 1), (0, 1, 1)
    for i in reversed(range(n)):
        y = 1 + i * (h - 8) / (n + .6); b = (w / 2 - 1.5) * (i + 1.4) / (n + .4); q = (h - 6) / n + 2
        c.poly([(m - b, y + q), (m + .5, y), (m + b + 1, y + q)], G); c.poly([(m + 2, y + q), (m + .5, y), (m + b + 1, y + q)], D)
        if snow: c.poly([(m - b * .75, y + q * .72), (m + .5, y), (m + b * .5, y + q * .5), (m + 1, y + q * .45), (m - b * .2, y + q * .7)], W)
    c.outline(K); return c
def snowman():
    c = new(22, 28); c.disc(10.5, 20, 7.4, W, 6.6); c.disc(10.5, 10, 5, W, 4.8); c.mix(c.in_disc(13, 21, 5, 5), .5, (2, 2, 3)); c.rect(5, 3, 12, 2, K); c.rect(7, 0, 8, 4, K); c.outline(K); c.rect(7, 13, 8, 2, (3, 0, 0)); c.rect(13, 14, 2, 4, (3, 0, 0))
    c.rect(8, 8, 1, 2, K); c.rect(12, 8, 1, 2, K); c.rect(10, 10, 4, 1, (3, 1, 0)); c.rect(10, 18, 1, 1, K); c.rect(10, 21, 1, 1, K); c.line(3, 16, 0, 11, 1, (2, 1, 0)); c.line(18, 16, 21, 11, 1, (2, 1, 0)); return c
def cabin():
    c = new(38, 32); c.rect(5, 15, 28, 15, (2, 1, 0))
    for y in range(17, 30, 4): c.rect(5, y, 28, 1, K)
    c.poly([(1, 17), (9, 4), (29, 4), (37, 17)], W); c.poly([(1, 17), (3, 14), (35, 14), (37, 17)], (2, 2, 3)); c.rect(26, 0, 5, 9, (3, 0, 0)); c.rect(25, 0, 7, 2, W); c.rect(8, 19, 8, 7, (3, 3, 0)); c.rect(11, 19, 1, 7, K); c.rect(21, 19, 7, 11, (3, 1, 0)); c.outline(K); return c
def rock(): c = new(22, 14); c.poly([(1, 12), (4, 5), (10, 1), (17, 4), (21, 12)], (1, 1, 1)); c.poly([(4, 6), (10, 1), (17, 4), (14, 6), (11, 5), (8, 8)], W); c.outline(K); return c
def igloo():
    c = new(32, 20); c.disc(14, 18, 12.6, W, 15); c.a &= c.Y < 18; c.mix(c.a & (c.X > 17), .5, (2, 2, 3))
    for y in (7, 12): c.put(c.a & (np.abs(c.Y - y) < .5), (1, 2, 3))
    for x, y in ((10, 8), (18, 8), (6, 13), (14, 13), (12, 3)): c.rect(x, y, 1, 4, (1, 2, 3))
    c.disc(24, 18, 6, W, 9); c.a &= c.Y < 18; c.outline(K); c.disc(25, 18, 3.6, K, 6.4); c.a &= c.Y < 19; return c

def tower(w, h, wall, side, lit, seed, top):
    c = new(w, h); r = np.random.default_rng(seed); c.rect(1, 5, w - 2, h - 6, wall); c.rect(w - 7, 5, 6, h - 6, side)
    c.poly([(1, 6), (5, 2), (w - 1, 2), (w - 1, 6)], (2, 1, 2))
    for y in range(9, h - 7, 5):
        for x in range(4, w - 4, 5): c.rect(x, y, 3, 3, lit if r.random() < .62 else (0, 0, 1))
    c.rect(w // 2 - 3, h - 6, 6, 5, (3, 3, 0)); c.outline(K)
    if top: c.rect(5, 0, w - 10, 4, top)
    return c
def shop():
    c = new(38, 28); c.rect(2, 5, 34, 22, (1, 0, 2)); c.rect(4, 14, 14, 9, (3, 3, 0)); c.rect(22, 14, 10, 13, (3, 2, 1)); c.rect(26, 15, 1, 12, K); c.rect(4, 18, 14, 1, (3, 2, 1))
    for i in range(6): c.rect(2 + i * 6, 9, 3, 4, W); c.rect(5 + i * 6, 9, 3, 4, (3, 0, 1))
    c.a &= c.X < 37; c.rect(8, 0, 22, 7, K); c.rect(9, 1, 20, 5, (3, 0, 1)); c.rect(11, 2, 3, 3, W); c.rect(16, 2, 3, 3, W); c.rect(21, 2, 3, 3, W); c.rect(26, 2, 1, 3, W); c.outline(K); return c
def lamp():
    c = new(24, 28); c.mix(c.in_disc(11.5, 24, 11, 3.5), .5, (3, 2, 1)); c.mix(c.in_disc(11.5, 5, 6, 5), .45, (3, 3, 0)); c.rect(11, 6, 2, 19, (2, 1, 2)); c.disc(11.5, 5, 3.2, (3, 3, 0)); c.disc(11.5, 5, 1.6, W); return c
def night_tree(): c = new(22, 26); c.rect(9, 17, 3, 8, (1, 0, 2)); ball(c, 10.5, 10, 9.4, 9.4, (0, 2, 1), (0, 1, 1), (0, 0, 1)); c.outline(K); return c
def car():
    c = new(24, 15); c.rect(2, 6, 20, 6, (3, 0, 1)); c.poly([(6, 6), (8, 2), (15, 2), (18, 6)], (3, 0, 1)); c.poly([(8, 6), (9, 3), (14, 3), (16, 6)], (1, 1, 1) if 0 else W); c.outline(K); c.disc(6.5, 12, 2, K); c.disc(16.5, 12, 2, K); c.rect(21, 8, 2, 2, (3, 3, 0)); return c

# name: how many to try, on water, big ones first
THINGS = [[(mill, 1), (barn, 1), (pond, 1), (tree, 7), (hay, 2), (fence, 2), (bush, 5)],
          [(lighthouse, 1), (hut, 2), (boat, 2), (palm, 5), (parasol, 3), (castle, 2)],
          [(cabin, 1), (igloo, 1), (fir, 7), (snowman, 2), (rock, 4)],
          [(lambda: tower(28, 46, (1, 0, 2), (0, 0, 2), (3, 3, 0), 1, (3, 0, 1)), 2), (lambda: tower(34, 36, (0, 0, 2), (0, 0, 1), (3, 2, 1), 2, None), 2), (shop, 1), (night_tree, 4), (lamp, 5), (car, 3)]]
BGS = [meadow, seaside, snow, city]
def sheet(w):
    """All things of a world on one picture, and where each one is."""
    pics = [f() for f, _ in THINGS[w]]; x = y = rh = 0; R = []
    for c in pics:
        if x + c.w > 128: x = 0; y += rh; rh = 0
        R.append((x, y, c.w, c.h)); x += c.w; rh = max(rh, c.h)
    s = Canvas(128, y + rh, clear=True)
    for c, (x, y, *_) in zip(pics, R): s.paste(c, x, y)
    return s, R
if __name__ == '__main__':
    import sys
    from PIL import Image
    im = Image.new('RGB', (4 * 270 * 2, 262 * 2 + 262 * 2), 'gray')
    for w in range(4):
        b = [BGS[w](p) for p in (0, 1)]; s, R = sheet(w)
        for c, (x, y) in ((b[0], (w * 270 * 2, 0)), (s, (w * 270 * 2, 460)), (b[1], (w * 270 * 2, 520 + 120))):
            k = 2 if c is not b[1] else 1.5; a = np.dstack([c.im * 85, c.a * 255]).astype(np.uint8); q = Image.fromarray(a, 'RGBA').resize((int(c.w * k), int(c.h * k)), 0); im.paste(q, (x, y), q)
        for c in b: print(w, len(np.unique(c.im.reshape(-1, 3), axis=0)), end=' ')
        allc = np.unique(np.vstack([b[0].im.reshape(-1, 3), s.im[s.a]]), axis=0); print('with things', len(allc), [tuple(int(q) for q in v) for v in allc])
    im.save(sys.argv[1])
