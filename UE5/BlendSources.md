# Blender source recovery

[UE5 Rebuild v0.9.0](README.md) · Windows, Unreal Engine 5.9 · [Character editing](Characters.md)

[The reader](Tools/read_blend_metadata.py) opens the three supplied Blender 4.3 files as binary data, decompresses their Zstandard frames and reads the embedded SDNA schema. It follows object, collection, mesh, action and keyframe references without launching Blender or evaluating embedded code. The original files were opened read-only.

| Source | Designs | Objects | Mesh datablocks | Materials | Object actions | F-curves | Keys |
|---|---:|---:|---:|---:|---:|---:|---:|
| Players.blend | 33 | 5,901 | 14 | 2 | 5,769 | 52,131 | 2,528,718 |
| Fauna.blend | 40 | 1,076 | 990 | 272 | 1,036 | 2,464 | 251,328 |
| JumpScares.blend | 30 | 405 | 345 | 81 | 345 | 3,105 | 127,305 |

All three files use animated rigid objects. Each contains zero armatures, bones or pose channels. The 33 hero scenes also include 99 lights and 33 cameras. The generated `Characters.csv` lists all 103 models, their Unreal indices, clip markers and timing. The generated `Objects.csv` records the 7,382 object names, parent links, part assignments, local transforms and channel counts. `Summary.json` includes SHA-256 digests and every recorded block type.

## Geometry and motion in the original audit

* **Heroes.** The reader recovers the seven shapes Orb, Point, Claw, Armor, Rim, Fin and Hook in satin and glow variants. Each datablock provides 222 local positions and 240 polygons. The reader triangulates to 440 triangles, computes smooth normals from face directions weighted by corner angles and mirrors Y for Unreal. The resulting [profile bank](Content/RunnerData/assets/hero_profiles.bin) also records 4,563 ordered neutral part assignments. The [character authoring pass](Source/HouseRunnerAuthor/Private/RunnerCharacters.cpp) uses those shapes, splits UV seams and adds curved refinement on larger joints.
* **Hero accessories.** The [extra part bank](Content/RunnerData/assets/hero_extras.bin) stores the profile, slot, local transform, colour and finish of all 443 deployed parts at frame 96 and all 763 keyed ornaments at frame 97. Slot indices can change or be reused in flight. These are reference poses from the workshop’s nine performances over 120 frames at 12 fps. Live motion comes from the game’s responsive pose logic.
* **Wildlife.** Each of six clips has 17 Blender timeline frames at 24 fps. The game export keeps 16 samples per clip. The reader reconstructed all 95,040 sampled relative transforms from local XYZ Euler curves and parent links. The maximum absolute matrix-element difference versus `fauna.bin` was 0.00000325. All 990 parts had identical local vertex-position sets. Per-model triangle totals agreed across 238,590 triangles.
* **Apparitions.** The 41-frame performance at 30 fps includes Manifest, Lunge, Hold, Recoil and Dissolve markers. All 14,145 sampled relative transforms agreed with `scares.bin` within 0.00000186 per element. All 345 local position sets and per-model triangle totals agreed across 320,194 triangles.

The bank comparison checks positions, triangle counts and sampled transforms. It does not compare per-corner normals, triangle ordering, between-key interpolation or final rendered pixels. The reader targets these particular 64-bit little-endian files. It skips general-purpose dependency graph evaluation, modifiers and driver expressions.

## Repeat the audit on Windows

The repository retains [Players.blend](../tools/heroes/Players.blend), [Fauna.blend](../tools/fauna/Fauna.blend) and [JumpScares.blend](../tools/horror/JumpScares.blend) under `tools` at the repository root. The UE5 project uses the saved assets at runtime. The Blender files are only required to repeat this audit or recover the data for character generation.

Use 64-bit Python and a compatible x64 `libzstd.dll`. Run PowerShell from the UE5 directory containing `HouseRunner.uproject`. Set `UE_ROOT` to your Unreal Engine 5.9 installation and `ZSTD_DLL` to the full path to the DLL.

```powershell
$python = Join-Path $env:UE_ROOT 'Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe'
& $python -I -B .\Tools\read_blend_metadata.py --zstd $env:ZSTD_DLL
if ($LASTEXITCODE) { throw 'Blender audit failed' }
& $python -I -B .\Tools\read_blend_metadata.py --zstd $env:ZSTD_DLL --profiles
```

The first command refreshes the three reports under `Verification/Blend`. Keep them local. `Objects.csv` provides the names required by `-run=RunnerAuthor -Characters`. The second command checks the saved hero profiles and accessory banks byte for byte. It creates missing banks and refuses to replace a different file. For a read-only check of existing banks, confirm both files exist before running `--profiles`.
