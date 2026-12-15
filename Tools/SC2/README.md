# SC2 asset tooling

Server root: `/mnt/avalanche_old/starcraft-pov`. Proprietary assets and dependency checkouts stay outside this repository under `assets/` and `tools/`.

Pinned upstreams:
- CascLib https://github.com/ladislav-zezula/CascLib commit `52f2edcfad3bf8ba5d88154ae6a1b79348fbe779` (MIT).
- M3Studio https://github.com/Solstice245/m3studio commit `bef1b08136d73d6b530d07068dbb510aeba4c6db` (GPL-2.0).
- Blender portable 3.6.23 from https://download.blender.org/release/Blender3.6/blender-3.6.23-linux-x64.tar.xz.

Copy these own CLI sources into external `tools/`, clone CascLib there, apply `casclib-no-decryption.patch`, then build with `cmake -S CascLib -B CascLib/build -DCMAKE_BUILD_TYPE=Release -DCASC_BUILD_TESTS=OFF` and `cmake --build CascLib/build -j4`. Compile each C++ CLI using C++20, `-LCascLib/build -lcasc` and a runtime rpath to that directory. The patch fails encrypted BLTE reads instead of using built-in keys.

`sc2_inventory` lists public `s2/eu` CDN catalog paths and logical sizes, without downloading file contents. `select60.py` verifies exactly 10 base units and 10 base buildings per race. `scoped_dependencies.py` resolves embedded DDS/M3A references and same-directory M3A files against that catalog. `sc2_library` now defaults to `scoped60-selection.txt`, skips existing nonempty files, retries twice at most, writes atomic partial files, and reserves 500 GiB free space. A failed/interrupted partial is safe to retry. It never removes previously downloaded assets.

Resume only the approved 60-object scope:

```bash
./Scripts/download_library.sh
```

For SSH-independent execution use `nohup ./Scripts/download_library.sh > /mnt/avalanche_old/starcraft-pov/assets/scoped60-progress.log 2>&1 < /dev/null &`. Track the returned PID, `assets/scoped60-receipts.tsv`, and `assets/scoped60-summary.json`. Do not resume the old full-library selection: user cancelled that scope.

The full catalogue contained 33,435 M3, 453 M3A and 49,286 DDS files, totalling 35,308,057,163 logical bytes (32.883 GiB). CDN container/cache overhead is additional and cannot be inferred from decoded file sizes.

M3Studio needs `m3studio-headless.patch` for background Blender. Exported FBX retains actions, skeleton and raw dimensions; materials are assembled by Unreal import scripts. `dds_to_png.py` uses Pillow because these DDS use DX10 compression unsupported by Blender 3.6. Normals are packed AG: `unpack_normals.py` reconstructs RGB, retaining raw images. Green-channel orientation still requires visual confirmation.

Terrain: only Mar Sara dirt, rocky, sand diffuse/normal pairs and marsaraskybox DDS were extracted. `convert_terrain.py` produces PNG and manifests. Terrain AG normal convention is documented by https://sc2mapster.wiki.gg/wiki/Texture_Files ; measured blue=0 and centered alpha/green support that packing. The auxiliary red channel is retained in raw PNG, not interpreted as normal X. Terrain tile scales are artistic hints, not source-engine scale metadata.

## Verified scope and import

The approved library finished with 60 canonical M3 and 412 dependent DDS,
305,569,784 logical bytes (291.4 MiB). Animations are embedded in M3; no external
M3A was required. CDN cache and converted artifacts add disk usage.

Nine models are exported and imported: Zergling, Marine, Medivac, Hydralisk,
Ultralisk, Firebat, Bunker, Barracks, SupplyDepot. They retain 171 source actions.
`export_sc2.py` adds a neutral SC2Root, parents original roots without changing
their bind transforms, and verifies sampled pose matrices before/after.
`validate_fbx.py` checks one root and matching bone/action counts independently
in binary FBX. See `assets/converted/single-root-validation.json`.
Canonical animation matching uses the exact `_Armature_Stand_full`-style suffix
to avoid selecting Build A/B/C Stand as the normal Stand animation.

For a scoped retry, set `SC2_IMPORT_UNITS=bunker,barracks,supplydepot` when running
`Scripts/import_sc2.py` in Unreal. Valid identifiers are the nine lowercase model
names above, with SupplyDepot written `supplydepot`. Unset it for all nine.
The script merges selected entries into `assets/unreal-import-receipt.json`,
preserves previous successful entries, and recalculates errors over all nine.
Unreal paths include `/Game/Imported/SC2/Barracks/Barracks.Barracks` and
`/Game/Imported/SC2/SupplyDepot/SupplyDepot.SupplyDepot`; each has `Stand.Stand`.

Use the same environment for every Unreal commandlet:

```bash
ROOT=/mnt/avalanche_old/starcraft-pov
export TMPDIR="$ROOT/tmp"
export UE_LocalDataCachePath="$ROOT/cache/Local"
export UE_SharedDataCachePath="$ROOT/cache/Shared"
```

Changing or omitting these cache paths can trigger a separate cold shader build.
UE 5.9 `MaterialEditingLibrary.recompile_material` calls FinishCompilation
synchronously; active shader workers explain long gaps in script output.

The original Mar Sara panorama is used on a hemisphere, and the original Marine
rifle is used for first-person weapon geometry. Barracks and SupplyDepot replace
two prototype exterior buildings. The walk-in bunker remains prototype geometry;
the closed original Bunker is imported but does not replace that playable interior.
Original Marine arms are not yet a verified result.

Editor smoke is verified in `logs/smoke-editor.log` by SCPOV_SMOKE_PASS,
SCPOV_VICTORY and SCPOV_SMOKE_EXIT_SUCCESS. Packaged Linux build/run success is
not yet verified.
