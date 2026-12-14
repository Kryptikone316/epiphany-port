#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Builds epiphany.mipsel for the Data Frog SF3500 (MIPS32r2 74Kc, hard float, SDL 1.2 on the device).
#
#   MIPS_PREFIX=/path/to/mips-mti-linux-gnu- SYSROOT=/path/to/sysroot ./build_sf3500.sh
#
# Defaults point at the sf3000-work Buildroot host tools. -O2 only: no -ffast-math, no -mdspr2.
# DEV=1 builds epiphany-dev.mipsel with the EPIPHANY_PAD / EPIPHANY_SHOT test hooks.
set -eu
HOST=${HOST_DIR:-$HOME/handhelds/sf3000-work/buildroot/output/host}
MIPS_PREFIX=${MIPS_PREFIX:-$HOST/bin/mips-mti-linux-gnu-}
SYSROOT=${SYSROOT:-$HOST/mipsel-buildroot-linux-gnu/sysroot}

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
CC=${CC:-${MIPS_PREFIX}gcc}
CXX=${CXX:-${MIPS_PREFIX}g++}
STRIP=${STRIP:-${MIPS_PREFIX}strip}
cd "$HERE"   # compile with relative paths, so the binary does not depend on where the tree is

DEVFLAG=""; OUTNAME=epiphany; OBJ=obj-sf3500
if [ "${DEV:-0}" = 1 ]; then DEVFLAG="-DEPIPHANY_TESTHOOKS"; OUTNAME=epiphany-dev; OBJ=obj-sf3500-dev; fi
FLAGS="-EL -mips32r2 -mtune=74kc -mhard-float --sysroot=$SYSROOT -O2 -DSF3500 $DEVFLAG -Wall -Wno-unused-result -Wno-write-strings -Wno-deprecated"
DEFS='-DRESOURCE_PATH="./data"'
# sf3500 first: its SDL/SDL_mixer.h stands in for the real library, which the device does not have
INC="-Isf3500 -Isrc -Isrc/fonts -DHAVE_CONFIG_H"
PRE="-include stdio.h -include stdlib.h -include string.h"
mkdir -p "$OBJ"

for f in src/*.cpp src/entities/*.cpp src/fonts/*.cpp src/tinyxml/*.cpp sf3500/*.cpp; do
	o="$OBJ/$(echo "$f" | tr / _ | sed 's/\.cpp$//').o"
	if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ -n "$(find src sf3500 -name '*.h*' -newer "$o" -print -quit)" ]; then
		echo "  $f"
		$CXX $FLAGS -std=gnu++14 $PRE $INC $DEFS -c "$f" -o "$o"
	fi
done
for f in src/fonts/*.c; do
	o="$OBJ/$(echo "$f" | tr / _ | sed 's/\.c$//').o"
	if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then
		echo "  $f"
		$CC $FLAGS $PRE $INC $DEFS -c "$f" -o "$o"
	fi
done
$CXX $FLAGS -o "$OUTNAME.mipsel" "$OBJ"/*.o -lSDL -lpthread -ldl -lm
$STRIP -o "$OUTNAME.stripped.mipsel" "$OUTNAME.mipsel"
echo "built $HERE/$OUTNAME.stripped.mipsel"
