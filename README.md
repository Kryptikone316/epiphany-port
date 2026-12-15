# Epiphany for the Datafrog SF3500

[Epiphany](https://sourceforge.net/projects/epiphany/) 0.7.0 (Giuseppe D'Aquì, Giuseppe Martino) is a free
Boulder Dash style game: dig through the earth, collect the gems, dodge falling boulders and bombs, and reach
the exit before time runs out. 23 levels, coloured doors and keys. GPL-2.0-or-later.

Options > Season switches the look between Classic (the original), Spring, Summer, Autumn and Winter (`SEASONS.md`).

This is a port to the SF3500 (MIPS32r2, SDL 1.2, no SDL audio device). See `NOTICE.md` for what changed and
`PLAYING.txt` for the controls.

- The first commit is the untouched upstream 0.7.0 release; the later ones are the port, so
  `git diff <first> HEAD` shows every change. Port changes in the game sources are marked `#ifdef SF3500`.
- `tools/make_seasons.py` regenerates `data/themes/` (the four seasons; Classic is the original) from the original bitmaps.
- `sf3500/` holds the device glue (display, gamepad, software mixer; `sf3500_glue.cpp` is new, the rest is shared
  with the other SF3500 ports) and a stand-in `SDL/SDL_mixer.h`.

## Build

    ./build_sf3500.sh          # epiphany.mipsel (stripped copy: epiphany.stripped.mipsel)
    DEV=1 ./build_sf3500.sh    # test build with EPIPHANY_PAD / EPIPHANY_SHOT hooks (scripted pad, screenshots)

Needs the Buildroot host toolchain `mips-mti-linux-gnu-gcc` 6.3 and its sysroot (override with `MIPS_PREFIX` and
`SYSROOT`). Install: copy `epiphany.stripped.mipsel` as `epiphany.mipsel` with `data/`, `run.sh`, `NOTICE.md` and
`boxart.png` to `roms/ports/epiphany/` on the card and `Epiphany.sh` to `roms/ports/`.
