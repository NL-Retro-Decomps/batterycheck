#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Put a built program in a folder with what goes along to players, and nothing of the game:
#
#   port/release/pack.sh linux|windows FOLDER
set -euo pipefail
system="${1:?usage: port/release/pack.sh linux|windows FOLDER}"
out="${2:?usage: port/release/pack.sh linux|windows FOLDER}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
mkdir -p "$out/LICENSES"
case "$system" in
    linux) strip -o "$out/batterycheck" "$root/port/build/linux/batterycheck" ;;
    windows) i686-w64-mingw32-strip -o "$out/batterycheck.exe" "$root/port/build/windows/batterycheck.exe" ;;
    *) echo "linux or windows, not $system" >&2; exit 1 ;;
esac
cp "$root/port/release/README.txt" "$out/README-port.txt"
if [ "$system" = windows ]; then
    sed -i 's/$/\r/' "$out/README-port.txt"        # for Notepad
fi
cp "$root/LICENSE" "$root/NOTICE.md" "$out"
cp "$root/LICENSES/MIT.txt" "$out/LICENSES"
