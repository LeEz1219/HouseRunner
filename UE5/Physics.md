# Apartment collision, destruction and repair

[UE5 Rebuild v0.9.0](README.md) · Windows, Unreal Engine 5.9 · [Surface guide](ArtDirection.md) · [Verification](VERIFICATION.md)

The Windows build combines fixed-step gameplay rules, Unreal collision queries and Chaos rigid bodies. The [Ubuntu and macOS test plan](VERIFICATION.md#ubuntu-and-macos-checks) separates CPU contact checks from the rendered pawn test. Only a native client can exercise the Unreal collision bridge and Chaos on each platform.

## Movement and camera

The default pawn is `ARunnerPawn`. Its root sphere sweeps against the apartment's native static meshes through `URunnerMovementComponent`. The map identifies every piece using its zero-based `HRPiece_N` tag. Gameplay positions in metres convert to Unreal coordinates as `(x, -y, z) × 1000`, so the default 3.45 mm contact radius occupies 3.45 Unreal units.

The game advances at 120 Hz. The movement solver divides fast motion into steps of at most 38% of the contact radius, applies the original grip, edge traversal and jump rules, then submits each proposed displacement to the pawn movement component. The swept position and sliding response feed the next gameplay step. The collision skin and a smaller retry sweep accommodate cooked triangle seams. Phase Walk suspends the ordinary sweep until a valid exit is found.

The two permanent floors, pieces 0 and 15, use continuous box collision in their static mesh assets. This matches the game's treatment of floorboards as a single support at each elevation and keeps detailed plank bevels from trapping the small pawn. Permanent floor bounds also apply after sliding. The other apartment pieces use their triangle geometry for collision.

[RunnerContacts](Source/HouseRunner/Private/RunnerContacts.cpp) reads 726 remodeled pieces identified by `UsesNewShape` from the compiled fracture bank. These indexed surfaces replace the original triangles and bounds in the contact solver, damage ledger and headless tests. The grid loader validates the original room signature and checksum before excluding retired IDs. [RunnerGrid](Source/HouseRunner/Private/Game/RunnerGrid.cpp) replaces only the remodeled contributors in memory. It clips each triangle to 4 cm columns, fills between facing surfaces of the same part and identifies walkable heights at column centers. Existing walls, floors, untouched props and their grid entries retain original detail. The grid still has 4 cm resolution. Multiple IDs can share cells and lose their contributions independently on damage.

The editor exporter and both readers share the [little-endian RFR1 layout](Source/HouseRunner/Private/RunnerFractureFormat.h). Each record is 32 bytes, each section 12 bytes and each vertex 76 bytes. The CPU reader uses the positions and verifies the CRC over the complete payload, including material data. The ports use the existing Windows source bank.

Both the game and editor require a refreshed bank to synchronize these CPU contacts after reauthoring. The indexed list is explicit so a low-detail Nanite fallback never silently replaces every unaffected contact surface. Update the ranges in `UsesNewShape` when adding more sculpted indexed parts. A missing bank leaves the original contacts available. An invalid individual record leaves its original contacts in place. `-RunnerChecks` requires all 726 replacements and verifies the suspended glass and shelf packet heights.

Camera obstruction, targeting and other room rays use the current world collision scene. The chase camera uses the gameplay eye and orientation, including the wider night vision lens. A continuous 1.6 mm sphere sweep at standard body size now covers gaps between the original camera rays. The current UE mesh collision also checks the proposed body centre on growth, the sphere at Phase Walk materialization and each candidate exit path. The original solver still checks contacts, clearance, containment and adhesion. The standalone `-RunnerChecks` test exercises the rules without the pawn collision bridge.

### Dog bed near the espresso bar

[RunnerBed](Source/HouseRunner/Private/RunnerBed.cpp) derives 20 convex outlines from the projected vertices of fabric group 405. [RunnerPawn](Source/HouseRunner/Private/RunnerPawn.cpp) installs a query-only closure on each piece. These surfaces cover the narrowing gap where a small character could get wedged under a corner. Each rises from 0.25 mm below the floor to a 24 mm shoulder, then tapers inward by up to 8 mm to meet the fabric at 37.5 mm.

Movement, growth, clearance and Phase Walk exits use the same geometry. Active Phase Walk can cross the obstacle. Sight, targeting and audio rays still use the fabric surface. Breaking one section opens only that section. An earlier Play in Editor run logged a separate initial overlap at PlantCart 2416 on the wall-grip route. The bed change does not address that overlap.

## Destruction and repair

Damage tracks the integrity of individual pieces, grouped props and their supports. When a section breaks, the game immediately hides its map actor and disables collision. The same piece ID updates movement and navigation geometry. At startup, seat traces link the two chair accessories to additional chair sections beneath their footprints. A break in one of those supports hides the garment until all linked supports return. The six sofa accessories retain their shared cushion dependencies. The [two newer sets](Source/HouseRunnerAuthor/Private/CouchSets.inl) use group 58 for Garnet and groups 68, 902, 63, 52 and 61 for Pearl. Their ten meshes are nonblocking. Each set stays hidden until every linked group has been repaired. Retired clothing, the scarf and replaced wall art stay excluded.

Glasses 3701, 3703, 3705 and 3707 hang from racks 3700, 3702, 3704 and 3706. Losing a rack drops its glass during the same impact. Breaking only a glass leaves the mounted rack intact. The hanging jars use the appropriate left or right cabinet panel. Nine pens, seven upper dishes and eight utensils have explicit internal supports, since a container rim is above the contact point. Bottles on the sink lip depend on the sink, and the pantry shelf stays mounted when jars beneath it break.

The support graph links successive nursery jars, pantry pouches and stacked trays in height order. For the TV shelf books and cases, cabinet contents and potted plants on trays, the solver projects the assembly center onto the support triangles within 3 mm of its base. This catches the shelf below the last two books even though the same mesh extends above it. Other props retain the original bottom-up support test based on bounds, height and shared footprint. The support graph is discrete. The limited integrity model and its two-stage hit response remain gameplay rules.

For each selected damaged section, the game partitions its compiled LOD 0 triangles using impact-biased cutting planes. The pieces share cut edges and retain the source section materials, vertex colours, normals and four UV channels. The renderer interpolates attributes at new vertices. Nested, nonintersecting closed outlines are filled in alternating layers so cavities stay open and islands retain their material. Complete open-sided rectangular slabs receive perimeter faces, and one-sided flat sheets gain thin backing. The new faces use a darker or exposed core tint. Unlit screens and printed graphics use a plain core to avoid spurious atlas images or glowing cuts.

Chaos simulates movable procedural meshes with continuous collision detection. Most fragments use a convex hull derived from their cut vertices. Upright and inverted goblets, nested bowls and the six propagation glasses use compound hulls grouped by height and angle around the intact vessel axis. Bands isolate the inside heel and the static waterline. Each shard remains one rigid body. The dominant material by exterior area sets friction, bounce, density, drag and impulse response. A 0.001 mass multiplier compensates for the enlarged linear scale. Original impulse samples and the distance from the blast determine launch velocity. Large pieces have lower angular speed. Loose bodies collide with the room and one another. They leave player movement, targeting, camera and navigation unobstructed. Removing another support wakes resting debris nearby.

The game caps loose bodies at 84 and removes them after 12 active seconds. The pawn adjusts acceleration to the original 5.8 m/s² in the enlarged world. Menu pauses preserve both linear and angular velocities. In Exploration, press **T** to repair the apartment, clear debris and restore visibility and collision. Survival disables manual repair.

The simulation keeps the original limit of 28 fragments per burst. A blast removing more than 28 sections prioritizes them by surface area and proximity. A section allocated one body can detach intact. Open curves without closed intersections can have exposed edges, and touching or crossing outlines can still produce imperfect caps. Hulls approximate concavity and use support samples on dense meshes. Single sheets need a small collision thickness. The cuts are geometric, and the material responses are estimates. Chaos determines how a fragment tumbles and where it lands. Shot streaks, secondary flecks and wildlife silk use instanced meshes.

## Editing and cooking fracture data

Edit the relevant `ApartmentMeshes` asset to change the surface that breaks. PIE reads live meshes. Cooked builds use the indexed file `Content/RunnerData/assets/fracture.bin`, staged loose with the other game data. This avoids retaining all apartment render buffers on the CPU. On Nanite assets this captures the conventional LOD 0 fallback. After apartment mesh edits, regenerate the file before cooking. Keep the original `HRPiece_N` tags, pivots and four-digit mesh suffixes. Moving an actor alone leaves its source placement, supports and navigation out of sync.

Back up the previous bank and build the Editor target. With the editor closed, set `UE_ROOT` to your Unreal Engine 5.9 installation and run the following from the directory containing `HouseRunner.uproject`.

```powershell
New-Item -ItemType Directory -Force -Path .\Verification\Fidelity | Out-Null
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor (Resolve-Path .\HouseRunner.uproject).Path -run=RunnerAuthor -FractureData -unattended -nosound -NullRHI
```

[Export code](Source/HouseRunnerAuthor/Private/RunnerFractureExport.cpp) reads all 4,838 indexed packages. This includes permanently protected and hidden geometry to keep stable IDs. Only damaged, playable sections can spawn debris. [Surface format](Source/HouseRunner/Private/RunnerFractureData.h) · [Partition and physics](Source/HouseRunner/Private/RunnerFracture.cpp)

Check for the export success message and 4,838 entries in the local `Verification/Fidelity/FractureBank.csv`. Review both the bank and mesh changes before cooking.

The loader checks the asset path, offsets, dimensions, section layout, indices and per-record CRC. Pass `-RunnerFractureBank` to test the cooked data path in PIE. A missing or unusable record falls back to the original library of editable convex pieces and logs the affected ID. The portable rules test uses the original headless debris integrator.

## Editing fallback shards

Open `Content/HouseRunner/Fragments` in the Content Browser. The 16 assets run from `SM_Shard_01` to `SM_Shard_16`. Each static mesh has an editable source LOD, oblique fracture faces, smaller beveled edge facets, hard normals, vertex color shading and the `MI_Debris` material. UV0 projects the surface pattern onto each facet. UV1 packs the facets into padded islands. In the Static Mesh Editor, enable **Simple Collision** to inspect the single convex hull.

When replacing a variant, keep its bounds 100 Unreal units across on each axis and center the pivot in those bounds. The pawn scales each axis independently to the damaged section. Update simple collision if the silhouette changes. Duplicate any edited variants before regenerating the set, since the authoring command writes the same package names.

## Fallback regeneration

The shipped assets are sufficient for play. To regenerate the set after modifying `Source/HouseRunnerAuthor/Private/RunnerFragments.cpp`, build the editor target and run the following from this project directory with the editor closed. The material `/Game/HouseRunner/Materials/MI_Debris` must already exist.

```powershell
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor (Resolve-Path .\HouseRunner.uproject).Path -run=RunnerAuthor -Fragments -unattended -nosound -NullRHI
```

The authoring command intersects deterministic sets of planes, bevels selected shared edges, checks the closed surface and builds the Chaos hull from the same corners. It reports the triangle and collision vertex counts for each saved asset. `Source/HouseRunner/Private/RunnerFragmentAssets.h` defines the count and package names used by both modules.

## Play verification

With the apartment map loaded, run **HouseRunner.Editor.NativeGameplay** in Session Frontend's Automation tab. Launching the editor with `-RunnerTestProfile` isolates settings and uses the default key bindings. The test drives the controller through all nine pads, a blocked floor sweep, jump, flight, hover and an uninterrupted grip route from floor to wall to ceiling. The vessel checks compare five full-depth traces against each intact surface, then check the first 20 mm for obstruction and trace outward toward the walls. It exercises partial chair and sofa support changes, samples wood, upholstery, glass and a mixed-material desk object, then blasts the supporting ceiling slab. The test checks sphere clearance, retained area, UVs, normals, hulls, movement, paused positions, restart, repair, Survival restrictions and the ultimate attack. It requests `PIE-Fracture.png`, `PIE-DaylightBreak.png` and `PIE-DaylightFall.png` from the normal player view alongside the other PIE screenshots. The second impact takes place at the work desk. The controller ascends and hovers over the breach, then restores the HUD and repairs the room.

For a focused dog-bed check, launch the Win64 Development game with `-RunnerTestProfile -RunnerTour -RunnerBedTest -unattended -nullrhi -nosound`. The [test](Source/HouseRunner/Private/Game/RunnerBedChecks.cpp) runs inside the isolated tour after the pawn synchronises with the apartment. Require a successful process exit and `PASS RunnerBedTest` in the new log. Exit status alone missed a failure in an earlier build. This mode checks movement and collision without rendering an image.
