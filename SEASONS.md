# Seasons (SF3500 port)

The original artwork is **Spring**. Options > Season switches the whole game to **Summer**, **Autumn** or
**Winter** at once, and the choice is remembered. Only the look changes: levels, rules, timing, sounds and music
are the same in every season, and so are the sprites whose colour carries meaning (gems, keys, doors, the exit,
the monsters and the explosions).

| | Summer | Autumn | Winter |
|---|---|---|---|
| Earth | bright grass with flowers | orange earth with fallen leaves | snow |
| Steel, brick, wood | sun-warmed sand tones | bronze, red brick, brown wood | frosted blue-grey |
| Boulders | sandstone | brown | white, snow on top |
| Player's shirt | aqua | orange | blue |
| Menus, title, text | teal stone, gold title, cream text | brown stone, red-orange title, amber text | blue stone, ice-blue title, pale text |

## How it is made

`tools/make_seasons.py` generates every file under `data/themes/<season>/gfx/` from the original bitmaps in
`data/gfx/` (a brightness-to-colour ramp per bitmap, a hue shift for the player's shirt, the title, the cursor and
the blue score font, a colour tint for the white fonts, and a few scattered flowers, leaves and snow crystals). The
output is deterministic: running the script again gives byte-identical files. Bitmap sizes, frame layout, colour
key and font separators are unchanged. The game looks for a file in `data/themes/<season>/gfx/` first and falls
back to `data/gfx/`; Spring has no folder of its own.

## Licence and credits

The original graphics are by Giuseppe D'Aquì and Antonio Malara, released with the game under the GNU General
Public License, version 2 or (at your option) any later version. The Summer, Autumn and Winter bitmaps are derived
from them (modified 2026-12-14, as the GPL asks to be stated) and are released under the same licence, as is the
generator script. No third-party artwork was added.
