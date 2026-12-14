#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -u

PORT_DIR=/mnt/sdcard/roms/ports/epiphany
cd "$PORT_DIR"
rm -f /mnt/sdcard/cubegm/port_error.txt

# The settings and the last level reached are kept in .epiphany in the port folder.
export HOME="$PORT_DIR"
export EPIPHANY_KEYLOG=1   # key events with times go to log.txt (while the controls are being tuned)
export LD_LIBRARY_PATH="$PORT_DIR:${LD_LIBRARY_PATH:-}"

# The port's own output goes to log.txt in the port folder, ending with an exit code line,
# so a problem can be diagnosed from the card.
rc=0
"$PORT_DIR/epiphany.mipsel" < /dev/null > log.txt 2>&1 || rc=$?
echo "EXIT CODE: $rc" >> log.txt
exit "$rc"
