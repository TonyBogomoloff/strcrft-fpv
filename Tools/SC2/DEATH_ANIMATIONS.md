# SC2 death and animation library

All commands run on my-server. Proprietary files stay under /mnt/avalanche_old/starcraft-pov/assets/library, outside Git. Existing scoped60 manifests and gameplay files are untouched.

The CLI supports --scope death or --scope all (default), with select/deps/verify phases. Death covers 30 base units; all adds original embedded actions, explicitly selected base expansion/morph forms, and associated Swarm/Void/optional/required M3A. Heroes, cosmetic skins and unrelated units are excluded. Frame ranges are stored as source milliseconds and equivalent 30-fps frames, not a claim about the original playback rate.

## Build downloaders

Uses the existing pinned CascLib checkout with casclib-no-decryption.patch. Encrypted content is rejected; no keys or authorization bypass are used.

```bash
ROOT=/mnt/avalanche_old/starcraft-pov
cd "$ROOT/tools"
for name in sc2_death_library sc2_animation_library; do
  cp "$ROOT/project/Tools/SC2/$name.cpp" "$name.cpp"
  g++ -std=c++20 "$name.cpp" -LCascLib/build \
    -Wl,-rpath,"$ROOT/tools/CascLib/build" -lcasc -o "$name"
done
```

## Download and verify

```bash
ROOT=/mnt/avalanche_old/starcraft-pov
CLI="$ROOT/project/Tools/SC2/animation_library.py"
python3 "$CLI" --scope death select
"$ROOT/tools/sc2_death_library" "$ROOT/assets/death-selection.txt"
python3 "$CLI" --scope death deps
"$ROOT/tools/sc2_death_library" "$ROOT/assets/death-dependencies.txt"
python3 "$CLI" --scope death verify

python3 "$CLI" --scope all select
"$ROOT/tools/sc2_animation_library" "$ROOT/assets/all-animation-selection.txt"
python3 "$CLI" --scope all deps
"$ROOT/tools/sc2_animation_library" "$ROOT/assets/all-animation-dependencies.txt"
python3 "$CLI" --scope all verify
```

Downloaders reuse nonempty files, retry at most twice, retain a 500 GiB disk reserve, and use separate death/all-animation receipts. Verification compares every selected file size with the CDN catalog and parses model sequence tables using pinned M3Studio io_m3.py without Blender or UE.

Results: assets/death-{manifest,coverage,summary}.json and assets/all-animation-{manifest,summary}.json. The all-animation manifest includes sequence names, ranges and source associations; its summary includes counts and per-unit Attack/Death coverage. Unresolved references, parse errors and size mismatches are explicit fields. Sequence counts count source entries, not distinct motions.

Two BlackOps models and ten Marine corpse props were removed from the final death selection after content review; already downloaded candidate files remain on disk. Expansion-specific death variants are retained. Ragdoll assets may require physics at runtime; possession of a sequence does not prove a reusable baked motion. No UE export, retargeting, gameplay integration or full visual validation is performed by this library workflow.


## Explicit coverage exceptions

All 30 units have Death-named source sequences. Literal Attack-named coverage is
27/30: Medivac is a nonattacking transport/healer; Baneling has no Attack-named
sequence (its Death clips cover the explosion); HighTemplar's base source contains
Spell A, Spell, Spell B and Stand Channel instead of Attack. These are explicit
coverage exceptions, not missing downloaded animation files. The manifest preserves
source names rather than guessing runtime ability mappings.

One optional texture reference remains unresolved: assets\textures\reaper_normal.dds
in the selected Reaper variant. The exact file is absent from the public catalog;
reapermercenary_normal.dds is not substituted. Verification permits only this exact
documented reference and fails any additional unresolved dependency.
