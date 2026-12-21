# Gameplay animation assets

Server root: /mnt/avalanche_old/starcraft-pov.

Run before the normal project build (assets remain outside Git):
```bash
ROOT=/mnt/avalanche_old/starcraft-pov
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_gameplay_deaths.py"
python3 "$ROOT/project/Tools/SC2/convert_gameplay_death_textures.py"
SC2_GATE_REFRESH=1 "$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/fix_death_visibility.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/validate_death_gate_transforms.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/verify_hidden_death_geometry.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_clean_medivac.py"
"$ROOT/tools/blender-3.6.23-linux-x64/blender" -b -t 2 --python-exit-code 1 -P "$ROOT/project/Tools/SC2/export_gameplay_clips.py"
```

Run Scripts/import_gameplay_animations.py as a UE Python commandlet AFTER import_sc2.py.
Use TMPDIR=$ROOT/tmp, UE_LocalDataCachePath=$ROOT/cache/Local and
UE_SharedDataCachePath=$ROOT/cache/Shared, with Vulkan SM5/offscreen as in build.sh.
Unset SC2_ANIMATION_STAGE for the complete idempotent import.
SC2_ANIMATION_STAGE=clips updates only animation clips for the nine existing skeletons;
SC2_ANIMATION_STAGE=verify reloads all receipt assets, checks skeleton identity
and positive UAnimSequence duration, without importing or modifying assets.
A separate verification commandlet may use -NullRHI and omit rendering flags.

Receipt: assets/gameplay-animations-receipt.json. It lists exact asset paths,
source clips, skeleton paths and actual GetPlayLength durations.

MarineDeath, ZerglingDeath and HydraliskDeath retain their own skeletons and UVs.
Materials are mapped from each source M3 mesh batch to its actual DDS layers,
including separate blood/bone surfaces; the base living-body material is not
blindly assigned. Missing default bone channels are filled from Armature_DEFAULTS.
A neutral SC2Root parents original roots; non-render meshes are excluded.
SC2 particle systems are not exported by this geometry pipeline.

Medivac StandWorkStart/StandWork/StandWorkEnd are ordinary UAnimSequence assets,
not UAnimComposite. Blender combines disjoint full and Land and Take Off
channels, fills missing defaults, and exports one clip per FBX. Legacy animation-only
FBX import uses the existing Medivac skeleton: no retargeting is performed.
Base six living meshes are not reimported by this script.


All runtime base and Death variant clips are exported with declared M3 sequence playback ranges, not Blender action.frame_range (which can include negative pre-roll and extended looping keys). The clip manifest records source names, ranges and expected durations. Import and reload verification assert each canonical clip duration matches its source range within one frame. Do not run exporter and importer concurrently: FBX files must be complete before Unreal reads them.

Death source m3_batching visibility is baked into per-mesh gate bones; original weighted hierarchies are duplicated preserving exact head/tail/roll. Visible pose matrices and actual hidden-mesh collapse are checked. Medivac opaque body regions are retained; additive glow and displacement shockwave regions are excluded from the opaque body export. Full import reapplies this cleanup after the base importer, preserving the existing skeleton and gameplay clips.
