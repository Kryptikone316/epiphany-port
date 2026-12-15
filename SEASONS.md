# Seasons (SF3500 port)

The original artwork is **Classic**. Options > Season switches the whole game between **Classic**, **Spring**,
**Summer**, **Autumn** and **Winter** at once, and the choice is remembered. Only the look changes: levels, rules,
timing, sounds and music are the same in every theme, and so are the sprites whose colour carries meaning (gems,
keys, doors, the exit, the monsters and the explosions).

The four seasons use flat colours with few tones, so that earth, walls and rocks stay easy to tell apart on a small
screen; the tunnels stay black in all of them.

| | Spring | Summer | Autumn | Winter |
|---|---|---|---|---|
| Earth | fresh light green, white and pink blossoms | deep green, yellow and white flowers | orange earth, red and yellow leaves | snow with pale-blue flecks |
| Steel, wood | lilac steel, warm wood | sandstone steel, golden wood | bronze steel, dark brown wood | blue steel, slate wood |
| Brick | rose | terracotta | deep red | blue, snow on top |
| Boulders | grey | sandstone | brown | pale blue, snow on top |
| Player's shirt | pink | aqua | orange | blue |
| Menus, title, text | green stone, pink title, blush text | teal stone, gold title, cream text | brown stone, red-orange title, amber text | blue stone, ice-blue title, pale text |

## How it is made

`tools/make_seasons.py` generates every file under `data/themes/<season>/gfx/`. The earth, brick and menu tiles are
drawn by the script; steel, wood and boulders keep the original shapes with their tones replaced by four or five
flat colours; the player's shirt, the title, the cursor and the blue score font get a hue change and the white fonts
a tint. The output is deterministic: running the script again gives byte-identical files. Bitmap sizes, frame
layout, colour key and font separators are unchanged. The game looks for a file in `data/themes/<season>/gfx/`
first and falls back to `data/gfx/`; Classic has no folder of its own.

## Licence and credits

The original graphics are by Giuseppe D'Aqui' and Antonio Malara, released with the game under the GNU General
Public License, version 2 or (at your option) any later version. The Spring, Summer, Autumn and Winter bitmaps are
derived from them or drawn for this port (modified 2026-12-14, as the GPL asks to be stated) and are released under
the same licence, as is the generator script. No third-party artwork was added.
