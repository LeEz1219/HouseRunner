# Character assets and playback

[UE5 Rebuild v0.9.0](README.md) · Windows, Unreal Engine 5.9 · [Blender sources](BlendSources.md) · [Surface guide](ArtDirection.md)

The Content Browser folder `/Game/HouseRunner/Characters` contains three cast folders. All use ordinary editable Static Mesh assets and `URunnerRigData` Data Assets. Each hero also has a second mesh for deployment and class ornament parts. The combined cast has **136 meshes and 103 rigs**.

| Folder | Cast | Motion |
| --- | ---: | --- |
| Heroes | 33 | Moving, climbing, jumping, hovering, deployment, attacks, class and ultimate effects use the gameplay rig. |
| Wildlife | 40 | Six 16-sample performances per animal with rigid dual-quaternion interpolation. |
| Apparitions | 30 | One 41-sample affine performance per scare, including squash and stretch. |

A full character generation writes `Verification/CharacterEnhancements.csv`. This local inventory lists each character, mesh path, bind slots, sampled motion count, source mesh sizes after authoring and added detail geometry. The `detail_triangles` column counts extra faces on fitted ornaments and surface detail before rendering. It excludes subdivision, contour reshaping, UV seams and normal-map detail. Main and accessory triangle totals already include added geometry. Names and geometry counts describe the generated assets, independent of which parts a given frame deploys.

## Original authoring measurements

The original authoring pass recorded 14 recovered profiles, 4,563 neutral assignments and 1,206 deployed and keyed ornament parts, with zero commandlet warnings or errors. The 103 inventory rows all have added geometry. They total 6,381,786 main mesh triangles and 699,624 accessory mesh triangles across the entire collection. Of these, 851,954 triangles form the new fitted details. The rig data contains 7,104 bind slots and 109,185 wildlife and apparition motion samples. Counts measure the generated source geometry at authoring time. A single frame renders only active models and visible parts.

| Added mesh feature | Count |
| --- | ---: |
| Raised plates, scutes and vanes | 4,777 |
| Tapered fibres and chitin spurs | 48,762 |
| Ring fittings, nodules and suckers | 1,966 |
| Curled strands, wisps and sutures | 898 |

The full counts verify generation coverage. They do not assess animation quality, individual edit workflows, portrait framing or visual match for every entry.

## What the source contributes

* Heroes use 14 recovered Blender profiles, 4,563 neutral part assignments and 1,206 deployed and ornament parts. The [Blender reader](BlendSources.md) generates `Verification/Blend/Objects.csv` for the authoring pass. The authoring code reads `hero_profiles.bin` and `hero_extras.bin` from the rebuilt project's `Content/RunnerData/assets`. These are recovered data files. The poses and class gestures stay responsive to speed, contact normal, flight and attacks through the gameplay rig and the supplied insignia data.
* The companion fauna and horror geometry banks supply positions, joint indices, appearance and sampled transforms. The generated `Verification/Blend/Characters.csv` identifies the corresponding scenes. Mesh authoring reflects source Y and uses the apartment's miniature world scale of 1,000 Unreal centimetres per source metre. Each apparition gets a separate portrait stage scale.
* The authoring pass splits hero longitude seams and poles, refines broad curved silhouette regions, projects animal and scare texture charts and preserves rigid joint boundaries. The generator adds shape-dependent fluting, plate grooves, surface markings, fitted keels, wing accents, bolts, suckers, curved strands and tapered fur or bristles. Examples include Cindercrest's raised scutes, Auralis's luminous dorsal pattern, the clothes moth's down and the Hollow Bride's fine streamers. Fittings, follicles and accents are procedurally placed on the imported parts. They share the host joint's motion.
* `/Game/HouseRunner/Materials/MI_Character` combines base colour, tangent-space surface detail, ambient occlusion, roughness, metallic and emission, with separate skin, fibre and alloy maps. The passive body and temporary ornament meshes use the same slot in play.

## Edit a character

1. Stop play. In the appropriate folder, open the `DA_` asset and its `SM_` mesh. For instance, use `Heroes/DA_00_Cindercrest` and `Heroes/SM_00_Cindercrest`. `SM_00_Cindercrest_Accessories` contains the matching deployed and class parts in their authored poses. It is normal for some parts to float when viewed separately.
2. For a simple pose edit, find a part label in **Bind Pose** and change the **Joint Offsets** entry at the same index. Translation is in centimetres in the moving joint's frame. Rotation and scale apply on top of the current animation. Bind Pose itself is the reference used to recover local vertices. Changing that reference has an inverse effect. Hero motion slots 1024 and above index the active class ornaments.
3. For shape edits, select the Static Mesh in Modeling Mode. Preserve **Allow CPU Access**, three UV channels, a populated LOD 0, normals and tangents. UV0 contains material coordinates. UV1 U holds the integer joint ID, shared by vertices on a rigid part. UV2 holds roughness and metallic. Vertex RGB supplies pigment and alpha controls emission, with 255 passive. Keep the original island assignments when cutting, merging or retopologizing. The runtime expects every triangle of a hero part to share a joint. Keep the character material in slot zero on the main mesh.
4. Wildlife and apparition transforms are editable under **Samples** in the Data Asset. The index is `(clip * FramesPerClip + frame) * BindPose.Num + joint`. Clip, frame and joint indices start at zero. Keep the frame and joint counts aligned. Wildlife clips have fixed gameplay order from Rest through Hurt. Heroes have zero stored sample rows because their pose is evaluated live.
5. Save and start a new session so the runtime loads the edited buffers. Open **Characters**, rotate a hero and preview flight and its class action. Use **Field guide** for wildlife clips and the scare gallery. In the apartment, check the hero in third person and wildlife in Survival.

## Runtime and authoring limits

The supplied Blender characters animate independent rigid objects. The matching UE implementation uses a native Data Asset rig and CPU surface deformation in movable `UProceduralMeshComponent` instances. Geometry, triangle indices, UVs, tangents, colours and the primary material are loaded from the saved Static Mesh assets. In rare cases where a live hero shape has no associated mesh slot, the runtime can construct its anatomical profile as a fallback. The rig has no UE Skeleton, Animation Blueprint, cloth, soft tissue or individual hair simulation. Deforming actor surfaces use standard rendering. Nanite is disabled on them. Collision and gameplay hit boxes are separate from appearance. The [character renderer](Source/HouseRunner/Private/RunnerCharacters.cpp) updates world transforms even when it skips a mesh refresh. On Performance it prioritises nearby animals, attacks and clip changes. It staggers distant visible poses over two frames and can space hidden updates 16 frames apart. On Balanced and High, distant animals outside the recent render window update every fourth frame. These choices affect mesh uploads, while the simulation continues to advance. Joint transforms preserve the handedness of mirrored parts. Hero roughness follows the live pose. Inactive studio rigs use a six-entry least recently used cache alongside the apartment's active models.

Menus, field-guide specimens and scare overlays are lit with three studio lights and rendered through a UE Scene Capture 2D into a 2048 × 2048 HDR portrait texture. The interface resolves four texture samples per pixel. The [apparition shader](Shaders/Apparition.ush) and [individual palettes](Source/HouseRunner/Private/Game/RunnerScareHues.inl) drive the 30 scare effects. The interface composites its inverse-opacity channel over the UI or gameplay view. A guide or scare portrait is rendered on the capture stage, separate from gameplay collision.

## Rebuilding the cast

Ordinary play and manual mesh edits use the saved packages. Regeneration is optional. Run the [Blender audit](BlendSources.md) first to create the required `Verification/Blend/Objects.csv` and check the two recovered hero banks. You also need `MI_Character`, the fauna and apparition banks and a built Editor target.

Close the editor and back up edited packages. From the directory containing `HouseRunner.uproject`, with `UE_ROOT` set to your Unreal Engine 5.9 installation, run

```powershell
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor (Resolve-Path .\HouseRunner.uproject).Path -run=RunnerAuthor -Characters -unattended -nosound -NullRHI
```

[BuildRunnerCharacters](Source/HouseRunnerAuthor/Private/RunnerCharacters.cpp) uses the [sculpting rules](Source/HouseRunnerAuthor/Private/RunnerCharacterSculpt.inl). A missing package can cause the whole character to be regenerated. Adding `-ForceCharacters` replaces every generated character package and rewrites the inventory. Review the changed files and test the affected animations in play before cooking.
