#!/usr/bin/env bash
set -euo pipefail
ROOT=/mnt/avalanche_old/starcraft-pov
export TMPDIR="$ROOT/tmp"
export UE_SharedDataCachePath="$ROOT/cache/Shared"
export UE_LocalDataCachePath="$ROOT/cache/Local"
ENGINE="$ROOT/engine/5.9.0"
PROJECT="$ROOT/project/StarcraftPOV.uproject"
"$ENGINE/Engine/Build/BatchFiles/Linux/Build.sh" StarcraftPOVEditor Linux Development "$PROJECT" -WaitMutex -NoUBA -MaxParallelActions=2
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_map.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_sc2.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_marine_rifle.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_marine_arms.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_terrain.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_sky.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_combat_material.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_jet.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" -nop4 -platform=Linux -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="$ROOT/builds" -unattended -utf8output -ubtargs="-MaxParallelActions=2 -NoUBA"
