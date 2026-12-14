#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Generates the Summer, Autumn and Winter looks of Epiphany (SF3500 port) from the original artwork.

Spring is the original artwork, untouched. The other seasons are recolours of the original bitmaps plus a few
drawn-on details (flowers, leaves, snow); nothing here changes a bitmap's size, frame layout or transparency,
and the gem, key, door, exit and monster sprites (whose colours are part of the gameplay) are not touched.

    python3 tools/make_seasons.py [data-dir]        (default: data, next to this tools folder)

Output: data/themes/<season>/gfx/<name>.bmp. The game falls back to data/gfx for any file a season lacks.
Derived from the original artwork by Giuseppe D'Aqui' and Antonio Malara (GPL-2.0-or-later); the results are
GPL-2.0-or-later too. Needs Pillow and numpy. The output is deterministic (fixed random seeds).
"""
import os
import sys
import numpy as np
from PIL import Image

KEY = (255, 0, 255)          # colour key and SFont separator pixels: always kept exactly
HERE = os.path.dirname(os.path.abspath(__file__))
DATA = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'data')
GFX = os.path.join(DATA, 'gfx')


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


def ramp_map(a, ramp, keep_black=True):
    """Recolour by brightness: darkest -> first colour, brightest -> last (luminance is stretched over the image)."""
    l = luma(a)
    live = ~(is_key(a) | (is_black(a) if keep_black else False))
    lo, hi = l[live].min(), l[live].max()
    t = np.clip((l - lo) / max(hi - lo, 1), 0, 1)
    pos = [p for p, _ in ramp]
    out = np.stack([np.interp(t, pos, [c[i] for _, c in ramp]) for i in range(3)], axis=-1).astype(np.float32)
    return np.where(live[..., None], out, a)


def hue_shift(a, target_hue, only_saturated=True, smin=0.35, vmin=0.2, relative=None):
    """Rotates the hue of coloured pixels to target_hue (degrees); grey and key pixels stay."""
    img = Image.fromarray(a.astype(np.uint8), 'RGB').convert('HSV')
    h = np.array(img).astype(np.float32)
    mask = ((h[..., 1] / 255 > smin) & (h[..., 2] / 255 > vmin)) if only_saturated else np.ones(h.shape[:2], bool)
    mask &= ~is_key(a)
    if relative is not None:
        h[..., 0] = np.where(mask, (h[..., 0] + relative * 255 / 360) % 256, h[..., 0])
    else:
        h[..., 0] = np.where(mask, target_hue * 255 / 360, h[..., 0])
    out = np.array(Image.fromarray(h.astype(np.uint8), 'HSV').convert('RGB')).astype(np.float32)
    return np.where(mask[..., None], out, a)


def tint(a, rgb):
    """Multiplies by a colour (white text -> tinted text); black and key pixels stay."""
    out = a * (np.array(rgb, np.float32) / 255)
    return np.where((is_key(a) | is_black(a))[..., None], a, out)


def dots(a, rng, colors, prob, size=1, frame=32):
    """Scatters small coloured dots (flowers, leaves, sparkle) without crossing a frame border."""
    h, w, _ = a.shape
    out = a.copy()
    n = int(h * w * prob)
    for _ in range(n):
        x, y = rng.integers(1, w - 1 - size), rng.integers(1, h - 1 - size)
        if (x % frame) + size >= frame or (y % frame) + size >= frame:
            continue
        c = colors[rng.integers(len(colors))]
        out[y:y + size, x:x + size] = c
    return out


def snow_top(a, rows, strength=0.85):
    """Whitens the top rows of every 32-pixel frame, fading downwards (snow lying on top of a tile or rock)."""
    h = a.shape[0]
    out = a.copy()
    live = ~(is_black(a) | is_key(a))
    for y in range(h):
        r = y % 32
        if r < rows:
            k = strength * (1 - r / rows)
            out[y] = np.where(live[y][:, None], out[y] * (1 - k) + 255 * k, out[y])
    return out


# ------------------------------------------------------------------ the seasons

SEASONS = ['summer', 'autumn', 'winter']

RAMPS = {
    # name: {season: ramp}
    'grass': {
        'summer': [(0, (12, 78, 12)), (0.5, (70, 170, 28)), (1, (200, 235, 80))],
        'autumn': [(0, (78, 34, 10)), (0.5, (178, 96, 26)), (1, (236, 178, 66))],
        'winter': [(0, (118, 138, 176)), (0.5, (208, 222, 240)), (1, (255, 255, 255))],
    },
    'steel': {
        'summer': [(0, (74, 62, 42)), (1, (255, 242, 206))],
        'autumn': [(0, (52, 30, 20)), (1, (232, 172, 112))],
        'winter': [(0, (44, 62, 104)), (1, (236, 246, 255))],
    },
    'boulder': {
        'summer': [(0, (62, 46, 30)), (1, (238, 208, 162))],
        'autumn': [(0, (42, 26, 20)), (1, (204, 152, 120))],
        'winter': [(0, (64, 84, 124)), (1, (250, 252, 255))],
    },
    'brick': {
        'summer': [(0, (120, 80, 30)), (1, (255, 236, 176))],
        'autumn': [(0, (52, 20, 14)), (1, (212, 112, 72))],
        'winter': [(0, (52, 62, 92)), (1, (212, 222, 242))],
    },
    'wood': {
        'summer': [(0, (96, 54, 12)), (1, (255, 204, 96))],
        'autumn': [(0, (62, 26, 10)), (1, (192, 102, 42))],
        'winter': [(0, (62, 72, 98)), (1, (204, 218, 238))],
    },
    'menu_back_tile': {
        'summer': [(0, (4, 20, 30)), (1, (66, 128, 140))],
        'autumn': [(0, (26, 10, 4)), (1, (120, 60, 24))],
        'winter': [(0, (14, 24, 46)), (1, (108, 130, 172))],
    },
}

TITLE_HUE = {'summer': 48, 'autumn': 18, 'winter': 195}          # the original green is 120
SHIRT_HUE = {'summer': 185, 'autumn': 28, 'winter': 225}         # the player's green shirt
FONT_TINT = {'summer': (255, 240, 200), 'autumn': (255, 206, 150), 'winter': (206, 232, 255)}
BLUE_FONT_HUE = {'summer': 45, 'autumn': 24, 'winter': 190}      # game_font is blue text


def build(season):
    rng = np.random.default_rng({'summer': 1, 'autumn': 2, 'winter': 3}[season])

    g = ramp_map(load('grass'), RAMPS['grass'][season], keep_black=False)
    if season == 'summer':     # flowers
        g = dots(g, rng, [(255, 236, 60), (255, 255, 255), (255, 120, 150), (250, 170, 40)], 0.006, size=2)
    elif season == 'autumn':   # fallen leaves
        g = dots(g, rng, [(196, 44, 20), (236, 196, 40), (150, 64, 16), (214, 112, 24)], 0.010, size=2)
    else:                      # sparkle and ice
        g = dots(g, rng, [(255, 255, 255), (255, 255, 255), (170, 196, 232)], 0.02)
    save(season, 'grass', g)

    save(season, 'steel', ramp_map(load('steel'), RAMPS['steel'][season]))

    b = ramp_map(load('boulder'), RAMPS['boulder'][season])
    if season == 'winter':
        b = snow_top(b, 11)
    save(season, 'boulder', b)

    br = ramp_map(load('brick'), RAMPS['brick'][season])
    if season == 'winter':
        br = snow_top(br, 6, 0.95)
    save(season, 'brick', br)

    save(season, 'wood', ramp_map(load('wood'), RAMPS['wood'][season]))

    # the player: only the green shirt changes colour
    save(season, 'player', shirt(load('player'), SHIRT_HUE[season]))

    # menus
    save(season, 'menu_back_tile', ramp_map(load('menu_back_tile'), RAMPS['menu_back_tile'][season]))
    save(season, 'menu_title', hue_shift(load('menu_title'), TITLE_HUE[season]))
    save(season, 'menu_selector', hue_shift(load('menu_selector'), TITLE_HUE[season], smin=0.3, vmin=0.15))
    for f in ('menu_font', 'time_font', 'credits_font', 'epifont'):
        save(season, f, tint(load(f), FONT_TINT[season]))
    save(season, 'game_font', hue_shift(load('game_font'), BLUE_FONT_HUE[season], smin=0.3, vmin=0.05))


def shirt(a, hue):
    """Moves only the player's green pixels (hue 80-160 degrees) to the season's shirt colour; hair and skin stay."""
    img = Image.fromarray(a.astype(np.uint8), 'RGB').convert('HSV')
    h = np.array(img).astype(np.float32)
    deg = h[..., 0] * 360 / 255
    mask = (deg > 80) & (deg < 160) & (h[..., 1] > 90) & (h[..., 2] > 60)
    h[..., 0] = np.where(mask, hue * 255 / 360, h[..., 0])
    out = np.array(Image.fromarray(h.astype(np.uint8), 'HSV').convert('RGB')).astype(np.float32)
    return np.where(mask[..., None], out, a)


if __name__ == '__main__':
    for s in SEASONS:
        build(s)
        print('wrote', s)
