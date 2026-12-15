#!/usr/bin/env bash
set -euo pipefail
ROOT=/mnt/avalanche_old/starcraft-pov
export TMPDIR="$ROOT/tmp"
export UE_LocalDataCachePath="$ROOT/cache/Local"
export UE_SharedDataCachePath="$ROOT/cache/Shared"
exec "$ROOT/builds/Linux/StarcraftPOV.sh" -windowed -ResX=1280 -ResY=720 -vulkan -sm5 "$@"
