#!/usr/bin/env bash
set -euo pipefail
# Deliberately limited to the approved 60 base objects and their dependencies.
root=/mnt/avalanche_old/starcraft-pov
exec 9>"$root/assets/scoped60.lock"
flock -n 9 || { echo "Scoped downloader already running" >&2; exit 1; }
"$root/tools/sc2_library" "$root/assets/scoped60-selection.txt"
python3 "$root/tools/scoped_dependencies.py"
"$root/tools/sc2_library" "$root/assets/scoped60-dependencies.txt"
