#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Generates the Spring, Summer, Autumn and Winter looks of Epiphany (SF3500 port).

Classic is the original artwork, untouched. The four seasons are built to be clean on a small screen: flat colours,
few tones, strong contrast between earth, walls and rocks (the tunnels stay black). The earth and bricks are drawn
here; steel, wood and boulders are the original shapes with their tones replaced by a few flat colours; the
player's shirt, the title, the cursor and the fonts are recoloured. The gem, key, door, exit, monster and
explosion sprites (whose colours are part of the gameplay) are not touched, and no bitmap changes size, frame
layout, colour key or font separators.

    python3 tools/make_seasons.py [data-dir]        (default: data, next to this tools folder)

Output: data/themes/<season>/gfx/<name>.bmp. The game falls back to data/gfx for any file a season lacks.
Derived from the original artwork by Giuseppe D'Aqui' and Antonio Malara (GPL-2.0-or-later); the results are
GPL-2.0-or-later too. Needs Pillow and numpy. The output is deterministic (fixed random seeds).
"""
import os
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'data')
GFX = os.path.join(DATA, 'gfx')
SEASONS = ['spring', 'summer', 'autumn', 'winter']


def load(name):
    return np.array(Image.open(os.path.join(GFX, name + '.bmp')).convert('RGB')).astype(np.float32)


def save(season, name, arr):
    d = os.path.join(DATA, 'themes', season, 'gfx')
    os.makedirs(d, exist_ok=True)
    Image.fromarray(np.clip(arr + 0.5, 0, 255).astype(np.uint8), 'RGB').save(os.path.join(d, name + '.bmp'))


def is_key(a):
    return (a[..., 0] > 250) & (a[..., 1] < 5) & (a[..., 2] > 250)


def is_black(a):
    return a.max(axis=-1) < 6


def luma(a):
    return a @ np.array([0.299, 0.587, 0.114], np.float32)


def flat_map(a, palette):
    """Replaces the tones of a bitmap by len(palette) flat colours (darkest -> palette[0]); black and key stay."""
    live = ~(is_key(a) | is_black(a))
    l = luma(a)
    lo, hi = l[live].min(), l[live].max()
    n = len(palette)
    idx = np.clip(((l - lo) / max(hi - lo, 1) * n).astype(int), 0, n - 1)
    pal = np.array(palette, np.float32)
    return np.where(live[..., None], pal[idx], a)


def tile8(tile):
    """A 32x32 tile repeated for the 8 identical frames of a 256x32 sheet."""
    return np.tile(tile, (1, 8, 1)).astype(np.float32)


def put(t, x, y, w, h, c):
    t[y:y + h, x:x + w] = c


# ------------------------------------------------------------------ drawn tiles

def earth(season, base, dark, light, decos, deco_size=2, seed=0):
    """Flat colour with a regular scatter of small flecks (one per 8x8 cell, jittered) and a few decorations."""
    rng = np.random.default_rng(seed)
    t = np.zeros((32, 32, 3), np.float32)
    t[:] = base
    cells = [(cx, cy) for cy in range(4) for cx in range(4)]
    order = rng.permutation(len(cells))
    n_deco = 4
    for k, i in enumerate(order):
        cx, cy = cells[i]
        x = cx * 8 + int(rng.integers(1, 5))
        y = cy * 8 + int(rng.integers(1, 6))
        if k < n_deco:
            put(t, x, y, deco_size, deco_size, decos[k % len(decos)])
        elif k < n_deco + 7:
            put(t, x, y, 2, 1, dark)
        else:
            put(t, x, y, 2, 1, light)
    return tile8(t)


def brick(face, face_hi, mortar, snow=False):
    t = np.zeros((32, 32, 3), np.float32)
    t[:] = face
    for y in range(32):
        row = y // 8
        if y % 8 == 7:
            t[y, :] = mortar
            continue
        if y % 8 == 0:
            t[y, :] = face_hi
        off = 8 if row % 2 else 0
        for x in range(0, 32, 16):
            xx = (x + off + 15) % 32
            t[y, xx] = mortar
    if snow:
        t[0:4, :] = (250, 252, 255)
        t[4, :] = (190, 214, 240)
    return tile8(t)


def menu_tile(base, stripe):
    t = np.zeros((96, 96, 3), np.float32)
    t[:] = base
    for y in range(96):
        for x in range(96):
            if (x + y) % 12 == 0:
                t[y, x] = stripe
    return t


def snow_cap(a, thick=3):
    """Flat snow on the top of every rock: the first `thick` pixels down from the top of each column."""
    out = a.copy()
    for fy in range(0, a.shape[0], 32):
        for fx in range(0, a.shape[1], 32):
            cell = out[fy:fy + 32, fx:fx + 32]
            live = ~(is_black(cell) | is_key(cell))
            for x in range(32):
                ys = np.nonzero(live[:, x])[0]
                if len(ys) == 0:
                    continue
                top = ys[0]
                for k in range(thick):
                    if top + k < 32 and live[top + k, x]:
                        cell[top + k, x] = (252, 253, 255)
                if top + thick < 32 and live[top + thick, x]:
                    cell[top + thick, x] = (196, 218, 242)
    return out


# ------------------------------------------------------------------ the seasons

P = {
    'spring': dict(
        earth=((150, 208, 64), (116, 176, 48), (190, 232, 104), [(255, 255, 255), (255, 154, 196)]),
        steel=[(72, 74, 110), (128, 130, 176), (176, 178, 220), (214, 216, 244), (255, 255, 255)],
        brick=((214, 150, 140), (236, 184, 170), (120, 74, 84), False),
        wood=[(120, 70, 40), (180, 112, 66), (226, 164, 104)],
        rock=[(84, 88, 98), (126, 132, 146), (170, 176, 190), (214, 220, 232)],
        tile=((26, 40, 28), (34, 52, 36)),
        title=335, shirt=335, font=(255, 236, 244), blue=330),
    'summer': dict(
        earth=((46, 156, 58), (28, 118, 44), (82, 190, 74), [(255, 226, 40), (255, 255, 255)]),
        steel=[(98, 74, 40), (158, 124, 70), (206, 174, 112), (238, 212, 156), (255, 246, 214)],
        brick=((206, 112, 66), (232, 148, 96), (110, 56, 36), False),
        wood=[(100, 56, 20), (170, 104, 40), (232, 168, 76)],
        rock=[(100, 88, 70), (146, 130, 104), (190, 172, 142), (230, 214, 184)],
        tile=((10, 38, 48), (16, 52, 64)),
        title=48, shirt=185, font=(255, 244, 204), blue=45),
    'autumn': dict(
        earth=((204, 122, 42), (156, 84, 26), (232, 160, 66), [(200, 50, 28), (244, 196, 48)]),
        steel=[(60, 34, 22), (104, 62, 38), (150, 96, 58), (196, 138, 84), (236, 190, 128)],
        brick=((150, 56, 40), (184, 84, 58), (62, 28, 24), False),
        wood=[(64, 30, 14), (112, 58, 26), (170, 100, 46)],
        rock=[(78, 62, 58), (116, 96, 88), (154, 130, 118), (194, 168, 152)],
        tile=((40, 18, 10), (52, 26, 14)),
        title=18, shirt=28, font=(255, 208, 150), blue=24),
    'winter': dict(
        earth=((236, 244, 255), (176, 204, 238), (255, 255, 255), [(130, 170, 224), (176, 204, 238)]),
        steel=[(34, 58, 112), (66, 104, 164), (112, 150, 204), (170, 204, 238), (236, 248, 255)],
        brick=((92, 118, 168), (130, 156, 204), (36, 52, 90), True),
        wood=[(52, 72, 110), (96, 124, 170), (160, 188, 226)],
        rock=[(58, 78, 118), (96, 120, 164), (146, 172, 208), (196, 218, 240)],
        tile=((16, 26, 52), (24, 38, 70)),
        title=195, shirt=225, font=(208, 234, 255), blue=190),
}


def shirt(a, hue):
    """Moves only the player's green pixels (hue 80-160 degrees) to the season's shirt colour; hair and skin stay."""
    h = np.array(Image.fromarray(a.astype(np.uint8), 'RGB').convert('HSV')).astype(np.float32)
    deg = h[..., 0] * 360 / 255
    mask = (deg > 80) & (deg < 160) & (h[..., 1] > 90) & (h[..., 2] > 60)
    h[..., 0] = np.where(mask, hue * 255 / 360, h[..., 0])
    out = np.array(Image.fromarray(h.astype(np.uint8), 'HSV').convert('RGB')).astype(np.float32)
    return np.where(mask[..., None], out, a)


def hue_shift(a, hue, smin=0.35, vmin=0.2):
    """Gives every coloured pixel the hue (degrees); grey and key pixels stay."""
    h = np.array(Image.fromarray(a.astype(np.uint8), 'RGB').convert('HSV')).astype(np.float32)
    mask = (h[..., 1] / 255 > smin) & (h[..., 2] / 255 > vmin) & ~is_key(a)
    h[..., 0] = np.where(mask, hue * 255 / 360, h[..., 0])
    out = np.array(Image.fromarray(h.astype(np.uint8), 'HSV').convert('RGB')).astype(np.float32)
    return np.where(mask[..., None], out, a)


def tint(a, rgb):
    out = a * (np.array(rgb, np.float32) / 255)
    return np.where((is_key(a) | is_black(a))[..., None], a, out)


def build(season):
    p = P[season]
    seed = SEASONS.index(season) + 1
    base, dark, light, decos = p['earth']
    save(season, 'grass', earth(season, base, dark, light, decos, seed=seed))
    save(season, 'steel', flat_map(load('steel'), p['steel']))
    face, hi, mortar, snow = p['brick']
    save(season, 'brick', brick(face, hi, mortar, snow))
    save(season, 'wood', flat_map(load('wood'), p['wood']))
    b = flat_map(load('boulder'), p['rock'])
    if season == 'winter':
        b = snow_cap(b)
    save(season, 'boulder', b)
    save(season, 'player', shirt(load('player'), p['shirt']))
    save(season, 'menu_back_tile', menu_tile(*p['tile']))
    save(season, 'menu_title', hue_shift(load('menu_title'), p['title']))
    save(season, 'menu_selector', hue_shift(load('menu_selector'), p['title'], smin=0.3, vmin=0.15))
    for f in ('menu_font', 'time_font', 'credits_font', 'epifont'):
        save(season, f, tint(load(f), p['font']))
    save(season, 'game_font', hue_shift(load('game_font'), p['blue'], smin=0.3, vmin=0.05))


if __name__ == '__main__':
    for s in SEASONS:
        build(s)
        print('wrote', s)
