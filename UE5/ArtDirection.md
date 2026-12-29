# Apartment materials and artwork

[UE5 Rebuild v0.9.0](README.md) · Windows, Unreal Engine 5.9 · [Character editing](Characters.md) · [Collision and fracture](Physics.md)

Open **Content → HouseRunner → Materials** in the Content Browser. Edit an `MI_` instance for a finish, or open its `M_` parent to change the graph for the whole family. Duplicating an instance and assigning it to one mesh slot keeps the other pieces unchanged.

The core set has seven parent materials, 21 instances and 43 textures. Additional poster and garment assets live in their own folders. The map is `/Game/HouseRunner/Apartment`. No generation step is needed for play.

## Pin-up prints and clothing

In the World Outliner, open **Apartment → Prints**. The apartment has 25 paper posters at 24 original wall-art locations. Cherry Sundae and Rosie share group 339. Look above the sectional for Peacock Fan. Each print has its own `SM_` mesh, `T_` texture and `MI_` instance in `/Game/HouseRunner/Lounge`. The [layout](Source/HouseRunnerAuthor/Private/Lounge.inl) maps each design to its wall, pivot and panel in the [source sheets](Art/WallSweep). Leave the superseded backing and artwork disabled. The room’s 4096² atlas serves other labels and screens.

The sectional carries six earlier accessories plus two five-piece lingerie sets. Select **Apartment → Sectional → CouchSets**. Garnet combines a black balconette and tanga with a rose lace suspender belt and seamed stockings. Pearl combines a blush plunge bra, high-cut briefs, fan lace belt and stockings over the folded blue layer. The two dining-chair garments are separate.

* Adjust each mesh in `/Game/HouseRunner/CouchSets`. In `Materials/CouchSets`, two parents, 20 instances and seven textures control the finishes. On the relevant instances inspect `Dye`, `Textile`, `Roughness`, `Coverage`, `EdgeDensity` and `FilamentSheen`.
* The nylon uses two-sided translucency. Hardware and trim use opaque materials. Review front and grazing angles under daylight and night lighting. Translucent layers can sort differently, and the static folds cannot drape around a moved support.
* Keep actor tags intact. The garments let the player pass through. Damage to a support hides its garments until repair restores every dependency. Test partial damage as well as a full reset.

[Patterns and fitted data](Art/Wardrobe) · [Placement](Source/HouseRunnerAuthor/Private/CouchSets.inl) · [Material graphs](Source/HouseRunnerAuthor/Private/CouchMaterials.inl)

## Safe regeneration

Work on a backed-up copy with the editor closed and the Editor target built. From the directory containing `HouseRunner.uproject`, set `UE_ROOT` to the UE 5.9 installation directory. This example runs the mesh audit.

```powershell
New-Item -ItemType Directory -Force -Path .\Verification | Out-Null
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor (Resolve-Path .\HouseRunner.uproject).Path -run=RunnerAuthor -Audit -unattended -nosound -NullRHI
```

The [commandlet](Source/HouseRunnerAuthor/Private/RunnerAuthorCommandlet.cpp) accepts these switches in place of `-Audit`.

| Switch | Effect |
|---|---|
| `-Materials` | [Create missing core packages](Source/HouseRunnerAuthor/Private/RunnerMaterials.cpp) while keeping existing finishes. |
| `-ReferencePrints` | Rebuild the shared print atlas and master, independent of the 25 individual wall prints. |
| `-SurveyCouch` | Survey the saved sectional geometry. Historical checkpoint files for fit comparisons are outside this source distribution. |
| `-CouchFinishes` | Rewrite the two sets’ textures, graphs and instances. Manual edits can be lost. |
| `-PlaceCouchSets` | Write ten fitted meshes and save the map. Check placement, contacts and support damage again before cooking. |

## Room finishes

The number in a `Finish_XX` mesh slot matches `MI_Room_XX`, with three glass variants for slot 06. Vertex colour carries the pigment for most surfaces. Plaster, timber and steel use UVs projected along the dominant face plane for consistent detail across neighbouring panels. The draped throws have their own continuous fabric coordinates.

| Slot | Finish | Detail to inspect |
|---|---|---|
| 00 | Eggshell paint and solid plastics | Roller grain, pitting and mottled roughness. The dark coffee swatch selects a smoother surface with a vertical amber gradient |
| 01–02 | Scuffed vinyl and terracotta | Recessed joints at 304.8 mm in source space, mineral flecks and pitting |
| 03 | Satin oak | Fine fibres, pin knots, subtle pores and continuous highlights. The cork swatch has a more matte finish |
| 04 | Fine knit | Small jersey loops with a soft nap and slight yarn variation. The texture names retain the `T_WovenLinen` prefix |
| 05 | Brushed steel | Directional striations, scratches and a metallic map |
| 06 | Glass | Per-pixel lit translucency, Fresnel opacity, screen-space reflections and separate pane, dry and chilled finishes |
| 07–09 | Warm, cool and amber light covers | Opal glass with adjustable colour and intensity |
| 10 | Television panel | Dark lacquer and low amber emission |
| 11–13 | Foliage, felt and polished coating | Leaf veins, soft fibres and low-roughness highlights |
| 14–15 | Printed graphics and luminous screens | Original 4096 × 4096 print atlas with paper detail or a smoother glowing surface |

**Oak and cloth.** The 2048 × 2048 `T_Oak` maps combine several scales of grain with a shallow bend around two pin knots per tile. The finest fibres vary along the board to break up streaks. Shallow relief and a narrow roughness range keep the surface satin at the player's low camera height. Horizontal boards run along the apartment's X axis. The 1024 × 1024 `T_WovenLinen` maps form 69 × 81 curved loops per tile. The [throw geometry](Source/HouseRunnerAuthor/Private/Throw.inl) supplies the large folds, two fabric faces, rolled hems and coloured binding for groups 63, 64, 68 and 902. These folds are authored shapes. The normal map supplies the fine stitch relief.

**Texture layout.** In `Materials/Textures`, each of the 14 generated finishes has an sRGB base-colour texture, a tangent-space normal map and a packed mask. The mask stores ambient occlusion in red, roughness in green and metallic in blue. The original grain bank contributes to the microtexture. Room UV0 addresses the original print atlas on slots 14–15, with a mip bias of −1 for sharper labels. UV1 carries surface detail coordinates and UV2.x holds the visibility value. `CavityStrength` adjusts its contribution to ambient occlusion. Direct light and shadows come from the Unreal scene.

**Tuning.** `Repeats` scales detail frequency. `BaseTint` multiplies colour. `RoughnessScale`, `MetallicBias` and `Specular` control reflections. `EmissiveGain` controls glow and `EmissionTint` colours the light covers. The authored surfaces keep their mip chains resident to retain nearby print and grain detail. The project disables texture streaming globally. Changing **Never Stream** on a texture alone will not enable streaming.

## Glass selection

The apartment has 291 indexed pieces with glass. The source gives these one finish ID. The split below follows the glass section dimensions and the original shader's two chilled cup locations. The original architecture group itself has no slot 06 geometry. The pane finish is used on thin inserts and upright panels.

| Instance | Piece count | Source group | Optical treatment |
|---|---:|---|---|
| `MI_Pane` | 26 | 368, 370, 406–408, 967–968 | Clear smooth sheet, 4.5 mm effective thickness, 98.1% transmission per mm |
| `MI_DryGlass` | 263 | Other dry glass | Glazed props, bottles and containers, 2.4 mm effective thickness, 93.5% transmission per mm |
| `MI_Room_06` | 2 | 255–256 | Cold drinks on the coffee table, refracting droplets and cool rim highlights |

`M_Pane` raises `TransmissionPerMM` to the power of the estimated optical path length, then reduces transmission by the Fresnel reflection. `ThicknessMM` sets the nominal thickness. The estimated path increases towards grazing angles, up to 1.34 times the nominal thickness. These are adjustable values for each finish. The dry graph has no droplets or screen distortion.

The chilled `M_Condensation` graph uses `TransmissionOpacity` for the centre, `FresnelPower` and `EdgeOpacity` for the rim, `BeadOpacity` for the droplets and `DropRefraction` for pixel normal offset. Condensation is limited to the two cups by material assignment. Both parents support screen-space reflections and adjustable rim tint. Off-screen objects can disappear from reflections. [Runtime quality settings](Source/HouseRunner/Private/RunnerQualitySettings.cpp) disable Lumen on Performance and enable front-layer translucent reflections on High. High on a GPU below 11,264 MiB of dedicated memory uses smaller allocations and a 100% scene scale, compared with 125% on full High. Transparent pieces use conventional mesh rendering.

## Characters and effects

* `MI_Character` blends scale, felt and brushed-steel textures. UV0 carries surface detail. UV1 identifies the joint. UV2.x selects surface roughness and UV2.y sets metallic response. Linear vertex RGB sets the pigment. Lowering alpha from 255 increases joint glow up to the `JointGlow` setting.
* `MI_Debris` shades solid fragments using the cut-stone maps. `MI_FX` uses the animated knit texture, soft Fresnel falloff and additive emission. Both read per-instance custom floats 0–2 for linear RGB and 4 for added emission. Solid debris also reads 3 for roughness and 5 for metallic response. Additive effects need positive emission. A dynamic material instance can drive `BaseTint` and `EmissiveGain`.

## Current finishes

The opt-in commandlet switches `-Materials -RefineFinishes` rebuild the apartment and pane masters and replace ten sets of BaseColor, Normal and ORM textures. Eggshell paint, vinyl, terracotta, brushed steel, condensation, leaf, felt, scale and cut stone use 2048 × 2048. Lacquer uses 1024 × 1024. Oak, knitted cloth, opal and the print bank retain their authored textures. Existing instances are editable. The runtime binds transient instances to room finishes 7–10 and 15 for the lighting cycle. The television panel responds to its position on the screen and the time of day.

Use `-SurfaceDetails` after rebuilding the props and before exporting fracture data. The [surface pass](Source/HouseRunnerAuthor/Private/RunnerSurface.cpp) writes vertex masks. On dry glass, vertex alpha below one encodes thickness as a fraction of 12.5 mm. Opposed surface samples outside the tracing range leave the nominal value intact. On selected wood and metal, lower alpha supplies wear and polish variation. Tune EdgeWear, WearTint and HandledRoughness on the room master or override its scalar parameters on an instance. Keep alpha on manually painted assets when editing. Back up all edited assets before running a generator.

## Further artwork

The apartment map, meshes and material instances are editable in Unreal. The original pre-Unreal room authoring scene is unavailable. The tileable finishes interpret the source shader, and many props share textures. Wear and thickness masks are geometric estimates. Keep print UVs and joint data intact when replacing texture coordinates.
