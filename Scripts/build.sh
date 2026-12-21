#!/usr/bin/env bash
set -euo pipefail
ROOT=/mnt/avalanche_old/starcraft-pov
export TMPDIR="$ROOT/tmp"
export UE_SharedDataCachePath="$ROOT/cache/Shared"
export UE_LocalDataCachePath="$ROOT/cache/Local"
unset SC2_ANIMATION_STAGE SC2_CLIP_UNITS SC2_EXPORT_UNITS SC2_IMPORT_UNITS
ENGINE="$ROOT/engine/5.9.0"
PROJECT="$ROOT/project/StarcraftPOV.uproject"
"$ENGINE/Engine/Build/BatchFiles/Linux/Build.sh" StarcraftPOVEditor Linux Development "$PROJECT" -WaitMutex -NoUBA -MaxParallelActions=2
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_map.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_sc2.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_gameplay_deaths.py"
python3 "$ROOT/project/Tools/SC2/convert_gameplay_death_textures.py"
SC2_GATE_REFRESH=1 "$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/fix_death_visibility.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/validate_death_gate_transforms.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/verify_hidden_death_geometry.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_clean_medivac.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_gameplay_clips.py"
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_gameplay_animations.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_marine_rifle.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_marine_arms.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_terrain.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_sky.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_combat_material.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/create_jet.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_playable_tank.py"
python3 "$ROOT/project/Tools/SC2/convert_tank_textures.py"
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_playable_tank.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_expansion.py"
python3 "$ROOT/project/Tools/SC2/convert_expansion_textures.py"
"$ENGINE/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$ROOT/project/Scripts/import_expansion.py" -unattended -AllowCommandletRendering -RenderOffscreen -vulkan -sm5 -nosound -NoSplash
"$ENGINE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" -nop4 -platform=Linux -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="$ROOT/builds" -unattended -utf8output -ubtargs="-MaxParallelActions=2 -NoUBA"
