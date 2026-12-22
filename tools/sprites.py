"""Animals, stations, tunnels, cow and logo: drawn with shapes, one pixel at a time."""
import numpy as np
from art import *
K, W, G1, G2 = (0, 0, 0), (3, 3, 3), (1, 1, 1), (2, 2, 2)
LIGHT, MID, DARK = (3, 0, 3), (2, 0, 2), (1, 0, 1)              # get the colour of the station in the game

def eyes(c, x, y, d, blink=False):
    for s in (-1, 1): c.disc(x + s * d, y, 1.6, K); c.put(c.in_rect(round(x + s * d) - 1, y - 1, 1, 1), W)

AW, AH = 22, 20
def animal(k):
    c = Canvas(AW, AH, clear=True); x = 10.5; pre = Canvas(AW, AH, clear=True)
    if k == 0:                                                   # chick
        c.poly([(9, 3), (7, 0), (11, 2), (12, 0), (14, 4)], (3, 2, 0)); c.disc(x, 11, 7.8, (3, 3, 0)); c.mix(c.in_disc(x, 13, 7, 5) & ~c.in_disc(x, 9.5, 7), 1, (3, 2, 0)); c.disc(8, 7.5, 2, (3, 3, 2))
        c.outline(K); c.poly([(7, 11), (14.9, 11), (11, 15.5)], (3, 1, 0)); c.rect(8, 12, 6, 1, (2, 0, 0)); eyes(c, x, 9, 4.6)
    if k == 1:                                                   # frog
        for s in (-1, 1): c.disc(x + s * 5, 5, 3.7, (0, 2, 0))
        c.disc(x, 12, 9, (0, 2, 0), 6.3); c.disc(x, 10.8, 8.4, (1, 3, 1), 4.8); c.outline(K)
        for s in (-1, 1): c.disc(x + s * 5, 5, 2.6, W); c.disc(x + s * 4.4, 5, 1.4, K)
        c.rect(5, 13, 12, 1, K); c.rect(4, 12, 1, 1, K); c.rect(17, 12, 1, 1, K); c.rect(9, 14, 4, 2, (3, 0, 0)); c.rect(9, 9, 1, 1, K); c.rect(12, 9, 1, 1, K)
    if k == 2:                                                   # pig
        for s in (-1, 1): c.poly([(x + s * 8.5, 1), (x + s * 2, 4), (x + s * 8, 9)], (3, 0, 2))
        c.disc(x, 11, 8.3, (3, 1, 2), 7.4); c.disc(x, 9.6, 7.6, (3, 2, 3), 5.6); c.outline(K)
        c.disc(x, 12.8, 3.9, K, 3.1); c.disc(x, 12.8, 3, (3, 1, 2), 2.2); c.rect(9, 12, 1, 2, K); c.rect(12, 12, 1, 2, K); eyes(c, x, 8, 4.8)
    if k == 3:                                                   # elephant
        for s in (-1, 1): c.disc(x + s * 6.6, 8.4, 4.2, (0, 1, 2), 5.4); c.disc(x + s * 7, 8.6, 2.4, (3, 2, 3), 3.4)
        c.disc(x, 8, 5.6, (0, 1, 3), 6); c.disc(x, 6.8, 4.8, (1, 2, 3), 4.5); c.rect(8, 10, 6, 7, (0, 1, 3)); c.disc(12.5, 16.5, 3, (0, 1, 3), 2.3); c.rect(8, 11, 2, 5, (1, 2, 3)); c.outline(K)
        c.rect(9, 12, 4, 1, (0, 1, 2)); c.rect(9, 14, 4, 1, (0, 1, 2)); eyes(c, x, 7.5, 3.6)
    if k == 4:                                                   # bunny
        for s in (-1, 1): c.disc(x + s * 3.6, 5, 2.6, (2, 1, 3), 5.4); c.disc(x + s * 3.6, 5.4, 1.1, (3, 2, 3), 3.8)
        c.disc(x, 13.2, 7.4, (2, 1, 3), 5.9); c.disc(x, 12, 6.6, (3, 2, 3), 4.4); c.outline(K); c.disc(x, 16, 3, W, 2); eyes(c, x, 11.6, 4)
        c.rect(10, 13, 2, 2, (3, 0, 2)); c.rect(10, 16, 1, 3, W); c.rect(11, 16, 1, 3, W)
    if k == 5:                                                   # fox
        for s in (-1, 1): c.poly([(x + s * 9.2, 0), (x + s * 1.5, 5), (x + s * 8, 10)], (3, 1, 0)); c.poly([(x + s * 7.6, 2.6), (x + s * 4, 5), (x + s * 7, 8)], K)
        c.poly([(1.6, 8), (5, 4), (16, 4), (19.5, 8), (18, 13), (11.5, 19), (9.5, 19), (3, 13)], (3, 1, 0)); c.poly([(2.5, 11), (8.5, 11.5), (10.5, 15), (12.5, 11.5), (18.5, 11), (17, 14), (11.5, 18.6), (9.5, 18.6), (4, 14)], W)
        c.poly([(6, 5), (15, 5), (12, 9), (9, 9)], (3, 2, 0)); c.outline(K); c.disc(x, 17, 1.8, K); eyes(c, x, 10, 4.2)
    return c
def animals():
    s = Canvas(AW * 3, AH * 2, clear=True)
    for k in range(6): s.paste(animal(k), k % 3 * AW, k // 3 * AH)
    return s

SW, SH = 50, 50
def station():                                                   # the end of the track is at (25, 38)
    c = Canvas(SW, SH, clear=True)
    c.rect(1, 37, 48, 10, G2); c.rect(1, 37, 48, 1, W); c.rect(1, 43, 48, 4, G1)                 # platform
    for i in range(2, 48, 6): c.rect(i, 43, 1, 4, K)
    c.rect(1, 41, 48, 1, (3, 3, 0))
    c.rect(4, 21, 42, 18, (3, 3, 2)); c.rect(4, 34, 42, 5, (3, 2, 1)); c.rect(42, 21, 4, 18, (3, 2, 1))   # walls
    for x in (6, 36): c.rect(x, 25, 8, 9, K); c.rect(x + 1, 26, 6, 7, (1, 2, 3)); c.rect(x + 1, 26, 3, 3, W); c.rect(x + 4, 26, 1, 7, K)
    c.disc(25, 31, 9, K); c.rect(16, 31, 19, 8, K); c.disc(25, 31, 7.5, G1); c.rect(18, 31, 15, 8, G1); c.disc(25, 33, 6, K); c.rect(19, 33, 13, 6, K)
    c.poly([(0, 24), (7, 9), (43, 9), (50, 24)], K); c.poly([(2, 22), (8, 10), (42, 10), (48, 22)], MID)            # roof
    for i in range(5): c.poly([(8 + i * 7.6 - (2.6 - i * .9), 22), (9.5 + i * 7, 10), (11.5 + i * 7, 10), (11 + i * 7.6 - (2.6 - i * .9), 22)], LIGHT)
    c.rect(2, 21, 46, 2, DARK)
    c.disc(25, 13, 13.6, K); c.disc(25, 13, 12.3, W); c.disc(25, 13, 10.8, LIGHT); c.mix(c.in_disc(25, 13, 10.8) & (c.Y > 15), .5, MID)
    c.outline(K); return c

HW, HH = 58, 46
def hill(front):                                                 # the start of the track is at (29, 34)
    c = Canvas(HW, HH, clear=True)
    c.disc(28.5, 38, 27.7, MID, 33.6); c.put(c.a & (c.Y > 42), DARK); c.a &= c.Y < 44
    c.shade(np.clip(np.hypot((c.X - 20) / 34, (c.Y - 10) / 40) - .12, 0, 1), LIGHT, MID, MID, DARK, mask=c.a.copy())
    for x, y in ((14, 18), (24, 9), (33, 16), (10, 30), (40, 12)): c.rect(x, y, 2, 1, LIGHT); c.rect(x + 1, y - 1, 1, 1, LIGHT)
    c.outline(K); c.a &= c.Y < 45
    x = 29 if front else 41; rx = 13 if front else 11
    c.disc(x, 32, rx, K, 14); c.rect(x - rx, 32, 2 * rx + 1, 12, K); c.disc(x, 32, rx - 1.3, G2, 12.7); c.rect(x - rx + 1, 32, 2 * rx - 1, 11, G2)
    for a in range(-90, 91, 26):
        t = np.radians(a); c.line(x + np.sin(t) * (rx - 5), 32 - np.cos(t) * 9, x + np.sin(t) * (rx - 1), 32 - np.cos(t) * 12.4, 1, G1)
    c.disc(x, 32.5, rx - 4.3, K, 9.3); c.rect(x - rx + 4, 32, 2 * rx - 7, 11, K)
    return c

def cow(k):                                                      # 0 stands, 1 jumps
    c = Canvas(26, 22, clear=True); y = 0
    leg = [(5, 14, 6), (9, 14, 6), (15, 14, 6), (19, 14, 6)] if k == 0 else [(1, 12, 3), (6, 15, 2), (18, 15, 2), (21, 12, 3)]
    for lx, ly, l in leg: c.rect(lx, ly, 3, l, W); c.rect(lx, ly + l - 1, 3, 1, G1)
    c.disc(12, 11, 9, W, 5); c.disc(8, 9.5, 3.2, K, 2.6); c.disc(15, 12.5, 2.8, K, 2); c.disc(10, 15.5, 2.5, (3, 1, 2), 1.5)
    c.disc(20.5, 7, 4.4, W, 4); c.disc(21.5, 9, 3.6, (3, 2, 2), 2.2); c.rect(16, 3, 2, 2, G1); c.rect(23, 3, 2, 2, G1); c.disc(17, 6, 1.5, K)
    c.outline(K); c.rect(19, 5, 1, 2, K); c.rect(22, 5, 1, 2, K); c.rect(20, 9, 1, 1, K); c.rect(23, 9, 1, 1, K); return c
def cows():
    s = Canvas(52, 22, clear=True); s.paste(cow(0), 0, 0); s.paste(cow(1), 26, 0); return s

def owl():                                                       # the station master: 0 looks, 1 cheers, 2 is sad
    s = Canvas(52 * 3, 58, clear=True); B, B2, C = (2, 1, 0), (1, 0, 0), (3, 3, 2)
    for k in range(3):
        c = Canvas(52, 58, clear=True)
        if k == 1:
            for d in (-1, 1): c.poly([(25.5 + d * 13, 34), (25.5 + d * 25, 17), (25.5 + d * 23, 32), (25.5 + d * 15, 44)], B); c.line(25.5 + d * 24, 20, 25.5 + d * 16, 36, 1.4, B2)
        else:
            for d in (-1, 1): c.disc(25.5 + d * 15, 41, 5, B, 11)
        c.disc(25.5, 40, 16.4, B, 15.6); c.disc(25.5, 44, 10.8, C, 11.4)
        for y in range(38, 54, 4):
            for x in range(16 + (y // 4 % 2) * 3, 36, 6): c.put(c.in_rect(x, y, 3, 1) & c.in_disc(25.5, 44, 10, 10.6), (3, 2, 1))
        for d in (-1, 1): c.poly([(25.5 + d * 17, 9), (25.5 + d * 6, 17), (25.5 + d * 16, 24)], B)
        c.disc(25.5, 25, 17.4, B, 12.6); c.disc(25.5, 21, 15, (3, 2, 1), 7)
        for d in (-1, 1): c.disc(25.5 + d * 7, 53.5, 4.6, (3, 2, 0), 2.6)
        c.outline(K)
        c.poly([(12, 12), (39, 12), (41, 17), (10, 17)], (0, 0, 2)); c.poly([(12, 12), (14, 3), (37, 3), (39, 12)], (0, 1, 3)); c.rect(12, 11, 28, 3, (3, 0, 0)); c.disc(25.5, 9, 3.4, (3, 3, 0)); c.disc(25.5, 9, 1.4, (3, 2, 0)); c.rect(16, 4, 10, 1, (1, 2, 3))
        m = c.in_poly([(12, 12), (14, 3), (37, 3), (39, 12)]) | c.in_poly([(12, 11), (39, 11), (41, 17.5), (10, 17.5)]); g = np.zeros_like(m); g[1:] |= m[:-1]; g[:-1] |= m[1:]; g[:, 1:] |= m[:, :-1]; g[:, :-1] |= m[:, 1:]; c.put(g & ~m, K)
        for d in (-1, 1):
            x = 25.5 + d * 7.4; c.disc(x, 26, 7.6, K); c.disc(x, 26, 6.5, W)
            if k == 0: c.disc(x - d * 1.4, 26, 3.6, K); c.disc(x - d * 1.4 - 1, 24.6, 1.3, W)
            if k == 1: c.disc(x, 27.6, 4.4, K, 4); c.disc(x, 29.4, 4.4, W, 4)
            if k == 2: c.disc(x - d, 28, 3.2, K); c.disc(x - d - 1, 27, 1.1, W); c.poly([(x - 8, 18), (x + 8, 18), (x + 8, 22 + (d > 0) * 3), (x - 8, 22 + (d < 0) * 3)], B)
        c.poly([(22, 29), (29.5, 29), (25.7, 36)], K); c.poly([(23, 29), (28.6, 29), (25.8, 34.6)], (3, 2, 0))
        if k == 2: c.disc(12, 35, 2.2, (1, 2, 3), 3)
        s.paste(c, k * 52, 0)
    return s

FAT = dict(S=['.####', '##...', '####.', '.####', '...##', '...##', '####.'], W=['##...##', '##...##', '##...##', '##.#.##', '#######', '###.###', '##...##'],
           I=['##', '##', '##', '##', '##', '##', '##'], T=['######', '######', '..##..', '..##..', '..##..', '..##..', '..##..'], C=['.####', '##..#', '##...', '##...', '##...', '##..#', '.####'],
           H=['##..##', '##..##', '##..##', '######', '##..##', '##..##', '##..##'], Y=['##..##', '##..##', '##..##', '.####.', '..##..', '..##..', '..##..'],
           A=['.####.', '##..##', '##..##', '######', '##..##', '##..##', '##..##'], R=['#####.', '##..##', '##..##', '#####.', '####..', '##.##.', '##..##'], D=['####..', '##.##.', '##..##', '##..##', '##..##', '##.##.', '####..'])
def logo():
    w, h = 176, 70; c = Canvas(w, h, clear=True); face = np.zeros((h, w), int)
    def word(word, cx, y0, k, arch):
        tw = sum(len(FAT[ch][0]) * k + k for ch in word) - k; x = cx - tw // 2
        for ch in word:
            g = FAT[ch]; cw = len(g[0]) * k; dy = int(arch * (((x + cw / 2 - cx) / (tw / 2)) ** 2))
            for j, r in enumerate(g):
                for i, p in enumerate(r):
                    if p == '#': face[y0 + dy + j * k:y0 + dy + j * k + k, x + i * k:x + i * k + k] = 1 + j
            x += cw + k
    word('SWITCH', 88, 5, 4, 5); word('YARD', 88, 37, 4, -5 + 5)
    m = face > 0
    m[1:] |= m[:-1].copy(); m[1:] |= m[:-1].copy()
    rim = m.copy()
    for _ in range(2):
        g = rim.copy(); g[1:] |= rim[:-1]; g[:-1] |= rim[1:]; g[:, 1:] |= rim[:, :-1]; g[:, :-1] |= rim[:, 1:]; rim = g
    c.put(rim, (0, 0, 1)); c.put(m, (2, 0, 0)); f = face > 0
    c.put(f, (3, 1, 0)); c.put(f & (face < 6), (3, 2, 0)); c.put(f & (face < 4), (3, 3, 0)); c.put(f & (face == 1), (3, 3, 2))
    c.mix(f & (face == 4), .5, (3, 3, 0)); c.mix(f & (face == 6), .5, (3, 2, 0))
    return c
if __name__ == '__main__':
    import sys
    from PIL import Image
    o = sys.argv[1]; L = [animals(), station(), hill(0), hill(1), cows(), logo(), owl()]; W_ = Image.new('RGB', (1100, 1000), (90, 170, 60)); x = y = 0; rh = 0
    for c in L:
        im = np.dstack([c.im * 85, c.a * 255]).astype(np.uint8); p = Image.fromarray(im, 'RGBA').resize((c.w * 5, c.h * 5), 0)
        if x + p.width > 1100: x = 0; y += rh; rh = 0
        W_.paste(p, (x, y), p); x += p.width + 8; rh = max(rh, p.height + 8)
    W_.save(o)
