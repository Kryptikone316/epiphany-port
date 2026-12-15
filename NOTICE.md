# Epiphany on the Datafrog SF3500

Epiphany is a free clone of Boulder Dash, version 0.7.0, written by Giuseppe D'Aqui'
and Giuseppe Martino (code and level design), with graphics by Giuseppe D'Aqui' and
Antonio Malara. It is released under the GNU General Public License, version 2 or (at
your option) any later version: `licenses/GPL-2.0.txt`, and the game's own `COPYING`.

Original game: https://sourceforge.net/projects/epiphany/

## What was changed for this port

- The video, gamepad and sound calls go through `sf3500/sf3500_glue.cpp`: SDL runs on its
  dummy video driver and every frame is handed to the handheld's display driver; the gamepad
  becomes key presses; the few SDL_mixer calls the game makes are mixed in software and played
  through the handheld's audio driver (Ogg Vorbis music through stb_vorbis).
- Source changes are marked `#ifdef SF3500`, apart from two bug fixes that also apply to other
  systems: the Level / volume menu labels returned a pointer into a string that was already
  freed (the label came out as garbage), and the in-game time string leaked a few bytes per frame.
- Start opens a pause menu (Resume, the two volumes, Restart Level, Exit to Main Menu; `src/menu_list_pause.*`). Upstream's pause key only slowed the game down.
- Options > Season: five looks for the game (Classic is the original artwork; Spring, Summer, Autumn and Winter are cleaner, flat-colour versions of it made by `tools/make_seasons.py`, see `SEASONS.md`). The settings file gets a `<theme>` entry.
- Options > Reset Game (asks twice): sets the unlocked level back to 0 and saves at once.
- When the gems left on the map can no longer reach the score the exit needs (a falling boulder destroys a sapphire it lands on), the bar shows "Gem lost! Restart" (`Game::check_gems_lost`). The rule itself is unchanged.
- Everything else, including all levels, sounds and music, is the upstream 0.7.0 release.

## Libraries and credits

- SFont (Karl Bartel, GPL or LGPL), TinyXML (Lee Thomason, zlib licence): both are in the
  upstream source.
- `stb_vorbis` (Sean Barrett): public domain / MIT.
- The display, audio and gamepad glue (`hwdisp`, `hwaudio`, `joykey`, `sf3500_mixer`) is derived from
  TreeFrogUI's pico286 SF3000 patch and is shared by the other SF3500 ports.
- Box art: floppy-disk illustration made for this collection.

## Source

This repository is the source of the build: the first commit is the upstream 0.7.0 release and the later ones are
the port, so `git diff` from the first commit lists every change. The packaged port also carries a tarball of it in `licenses/`.
