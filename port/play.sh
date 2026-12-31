#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Build the port when needed, and play it.
#
#   port/play.sh <game folder> [options]
#
# <game folder> is where the game is installed, the folder with Battery.exe in it. It is only read; your saved
# games and settings go to ~/.local/share/batterycheck. port/README.md lists the packages to install, --help the options.
set -e
[ $# -ge 1 ] || { sed -n '5,10s/^# \{0,1\}//p' "$0"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
game=$(cd "$1" && pwd)
shift
[ -f "$game/Battery.exe" ] || { echo "$game does not look like the installed game: it has no Battery.exe" >&2; exit 1; }
if [ ! -x "$here/build/linux/batterycheck" ]; then
    (cd "$here" && cmake --preset linux && cmake --build --preset linux -j "$(nproc)")
fi
exec "$here/build/linux/batterycheck" --game "$game" "$@"
