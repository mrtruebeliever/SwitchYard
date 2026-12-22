"""The trains are small 3D models (rounded solids), seen from above at an angle and rendered to pixel art in 32
directions. Only 0..16 are stored (right half, from up over right to down), the rest is mirrored in the game."""
import numpy as np
from art import *
K = .8                                     # how much one pixel of height moves things up on the screen
# the coat gets its colour in the game: these three are replaced
LIGHT, MID, DARK = (3, 0, 3), (2, 0, 2), (1, 0, 1)
BLACK, GREY, SILVER, WHITE = (0, 0, 0), (1, 1, 1), (2, 2, 2), (3, 3, 3)
GOLD, OCHRE, RED, WINE, CREAM = (3, 3, 0), (2, 1, 0), (3, 0, 0), (1, 0, 0), (3, 3, 2)
RAMP = dict(coat=(DARK, MID, LIGHT, WHITE), black=(BLACK, BLACK, GREY, SILVER), grey=(GREY, SILVER, WHITE, WHITE), white=(SILVER, WHITE, WHITE, WHITE),
            gold=(OCHRE, (3, 2, 0), GOLD, WHITE), red=(WINE, RED, RED, (3, 1, 1)), cream=(SILVER, CREAM, WHITE, WHITE), glass=((0, 1, 2), (1, 2, 3), (2, 3, 3), WHITE), inside=(BLACK, DARK, DARK, DARK))

def box(f0, f1, w, h0, h1, r):
    c, e = np.array([(f0 + f1) / 2, 0, (h0 + h1) / 2]), np.array([(f1 - f0) / 2 - r, w - r, (h1 - h0) / 2 - r])
    def d(f, s, h):
        q = [np.abs(v - c[i]) - e[i] for i, v in enumerate((f, s, h))]
        return np.sqrt(sum(np.maximum(v, 0) ** 2 for v in q)) + np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0) - r
    return d
def egg(f0, s0, h0, rf, rs, rh): return lambda f, s, h: (np.sqrt(((f - f0) / rf) ** 2 + ((np.abs(s) - s0) / rs) ** 2 + ((h - h0) / rh) ** 2) - 1) * min(rf, rs, rh)
def tube(f0, f1, h0, r):                   # lying, along the train
    return lambda f, s, h: np.sqrt((f - np.clip(f, f0, f1)) ** 2 + s ** 2 + (h - h0) ** 2) - r
def pipe(f0, r, h0, h1): return lambda f, s, h: np.maximum(np.hypot(f - f0, s) - r, np.abs(h - (h0 + h1) / 2) - (h1 - h0) / 2)
def wheel(f0, r, s0=6.6): return lambda f, s, h: np.maximum(np.hypot(f - f0, h - r) - r, np.abs(np.abs(s) - s0) - 1.1)

ENGINE = [('black', box(-12, 11, 6, 1, 5, 1)), ('red', box(11, 13.5, 6.5, 1.5, 5, .8)), ('coat', tube(-5, 6, 8.3, 6)), ('cream', egg(9, 0, 8, 4, 5.2, 5.2)),
          ('gold', lambda f, s, h: np.maximum(np.abs(np.hypot(s, h - 8.3) - 6), np.abs(f - 1) - .9) - .5),
          ('coat', box(-12.5, -4, 7, 3, 15, 1.5)), ('glass', box(-10.5, -5.8, 7.4, 9, 13, .3)), ('coat', box(-13.5, -3, 8, 14.6, 17.4, 1.2)), ('white', box(-11.5, -5, 4.2, 16.5, 18, .6)),
          ('black', pipe(4, 2.4, 12, 17)), ('gold', pipe(4, 3.1, 16.6, 18.8)), ('grey', wheel(-8, 3.4)), ('grey', wheel(0, 3.4)), ('grey', wheel(7, 3))]
EXPRESS = [('black', box(-12, 10, 6, 1, 4, 1)), ('coat', lambda f, s, h: np.maximum((np.sqrt(((f + 6) / np.where(f > -6, 20.5, 8)) ** 2 + (s / 7.4) ** 2 + ((h - 3) / 13) ** 2) - 1) * 7, 2 - h)),
           ('white', lambda f, s, h: np.maximum((np.sqrt(((f + 6) / np.where(f > -6, 20.9, 8.3)) ** 2 + (s / 7.7) ** 2 + ((h - 3) / 13.3) ** 2) - 1) * 7, np.abs(h - 5.5) - 1.3)),
           ('glass', lambda f, s, h: np.maximum((np.sqrt(((f + 6) / np.where(f > -6, 20.9, 8.3)) ** 2 + (s / 7.7) ** 2 + ((h - 3) / 13.4) ** 2) - 1) * 7, np.maximum(np.abs(h - 10.5) - 1.6, f + 3))),
           ('gold', lambda f, s, h: np.maximum(np.maximum(np.abs(s) - .9, np.abs(f + 9) - 4), np.abs(h - 16.5) - 3 + (f + 9) * .4)), ('grey', wheel(-7, 2.6)), ('grey', wheel(4, 2.6))]
def tub(f, s, h): return np.maximum(box(-9.8, 9.8, 7, 2.5, 9.5, 1.4)(f, s, h), -box(-8, 8, 5.2, 5, 14, 1)(f, s, h))
WAGON = [('black', box(-10.5, 10.5, 2, 2, 4, .5)), ('coat', tub), ('inside', box(-8, 8, 5.2, 4, 5.5, .2)), ('grey', wheel(-6, 3)), ('grey', wheel(6, 3))]

def render(parts, direction, size, high, up, q=4):                  # up: how far the ground point is below the middle
    a = direction * np.pi / 16; ca, sa = np.cos(a), np.sin(a); n = size * q; m = high * q
    Y, X = np.mgrid[0:m, 0:n].astype(float); X = (X + .5) / q - size / 2; Y = (Y + .5) / q - high / 2 - up
    hit = np.zeros((m, n), bool); col = np.zeros((m, n, 3), int)
    L = np.array([-.3, .42, .85]); L /= np.linalg.norm(L)
    def world(gx, gy, h): return gx * ca + gy * sa, -gx * sa + gy * ca, h
    for h in np.arange(21.5, 0, -.25):
        if hit.all(): break
        gx, gy = X, Y + K * h; p = world(gx, gy, np.full_like(gx, h))
        for name, d in parts[::-1]:
            w = (d(*p) <= 0) & ~hit
            if not w.any(): continue
            e = .4; g = [d(*world(gx + dx, gy + dy, h + dh)) - d(*p) for dx, dy, dh in ((e, 0, 0), (0, e, 0), (0, 0, e))]
            l = np.sqrt(sum(v * v for v in g)) + 1e-9; lam = sum(v / l * L[i] for i, v in enumerate(g))
            lev = np.digitize(lam, (.05, .66, .992)); col[w] = np.array(RAMP[name])[lev][w]; hit |= w
    c = Canvas(size, high, clear=True)                                     # majority vote per pixel
    for j in range(high):
        for i in range(size):
            b = hit[j * q:j * q + q, i * q:i * q + q]
            if b.mean() < .5: continue
            u, k = np.unique(col[j * q:j * q + q, i * q:i * q + q][b], axis=0, return_counts=True); c.im[j, i] = u[k.argmax()]; c.a[j, i] = True
    c.outline(BLACK); return c

def sheet(parts, dirs, w, h, up, per_row):
    rows = (len(dirs) + per_row - 1) // per_row; s = Canvas(per_row * w, rows * h, clear=True)
    for k, d in enumerate(dirs): s.paste(render(parts, d, w, h, up), k % per_row * w, k // per_row * h)
    return s
