# HouseRunner v0.9.0 • Character art gallery and workshop

[Windows UE5 Rebuild](README.md) · [Choose the project](#choose-the-right-project) · [Unreal Editor](#unreal-editor) · [Apartment gallery](#the-apartment-in-unreal-editor) · [Windows build](UE5/README.md) · [Quick player guide](UE5/PLAYER_GUIDE.md) · [Capture notes](UE5/VERIFICATION.md#screenshot-provenance)

This collection contains **33 playable heroes, 40 wildlife opponents and 30 jump-scare performances**. Start with one pose you can recognize in silhouette. For a first edit, try a brighter crest on Cindercrest, a wider opening on the mantis forelegs or a slightly later second lunge for the Raven. Each example exercises a different path from Blender to the screen.

[Heroes](#heroes) · [Hero workshop](#hero-workshop) · [Wildlife](#wildlife) · [Wildlife workshop](#wildlife-workshop) · [Apparitions](#apparitions) · [Lunge workshop](#lunge-workshop) · [Sound design](#sound-design) · [Unreal Editor](#unreal-editor) · [Verification](#verification)

**Content note** · The apparition plate contains close-up horror imagery. Its sound links open sudden stereo cues. The apartment views include lingerie and pin-up artwork. The illustrated plates are static. Open a plate at full resolution to inspect small parts. For abilities, targeting and counterplay see the [player guide](02-Game-Guide.md).

## Choose the right project

For the **v0.9.0 UE5 Rebuild**, open [HouseRunner.uproject](UE5/HouseRunner.uproject) in Unreal Engine 5.9.0 after [checking the LFS assets](06-Build-TheGame-.md#get-the-project-and-its-assets). Under **Content → HouseRunner → Characters** look for a `DA_` rig beside each `SM_` mesh. There are **103 rigs and 136 meshes**. The extra 33 meshes carry the heroes' deployed parts and ornaments.

**Find a model from its plate.** The gallery starts at 01 in each family. The [Unreal cast](UE5/Source/HouseRunner/Private/RunnerCharacterFrame.h) counts continuously from zero. Subtract one from the number on the plate, then add the family's first index.

| Plate and example | First index | Open in the Content Browser | Check the result |
|---|---:|---|---|
| Heroes · 01 Cindercrest | 0 | [Heroes/DA_00_Cindercrest](UE5/Content/HouseRunner/Characters/Heroes/DA_00_Cindercrest.uasset) | **C** → class **1**. Compare the folded crest and flight pose. |
| Wildlife · 29 Green mantis | 33 | [Wildlife/DA_61_Green_mantis](UE5/Content/HouseRunner/Characters/Wildlife/DA_61_Green_mantis.uasset) | **G** from title or pause → 29 → **5**. Watch the forelegs meet. |
| Apparitions · 26 Clockwork Raven | 73 | [Apparitions/DA_98_Clockwork_Raven](UE5/Content/HouseRunner/Characters/Apparitions/DA_98_Clockwork_Raven.uasset) | **G** → **Tab** → 26 → **Enter**. Check the lower bill on the second lunge. |

Read the three plates alongside the [character rigs](UE5/Characters.md) in the editor. The portraits, wildlife meshes and lunge poses document the **v0.2.0 source art** used for the rebuild. The [Unreal authoring pass](UE5/Source/HouseRunnerAuthor/Private/RunnerCharacters.cpp) adds geometry, so a count in a plate need not match a saved Static Mesh. The [Blender recovery notes](UE5/BlendSources.md) explain which parts and keys reached the new workshop.

### Blender projects and v0.2.0 bank exports

HouseRunner v0.2.0 uses a native C++ renderer and OpenGL. The game reads three compact banks at runtime. Neither Blender nor Unreal Editor is required for play. Work on a copy of each scene. The included authorship notes specify Blender 4.3.2. Use that series for the original F-curve scripts. Opening a file in a later editor alone does not verify that its Python export API is compatible. The Bash exercises, root `assets/` replacements and `Build/Ubuntu` examples throughout this workshop belong to that game.

| Edit | Open | What survives export | Runtime destination |
|---|---|---|---|
| Playable body, ultimate or trait | [Players.blend](tools/heroes/Players.blend) | Selected changes to pigment, size and position, two animation layers, complete ornament transforms | [insignia.bin](assets/insignia.bin) |
| Opponent | [Fauna.blend](tools/fauna/Fauna.blend) | Triangle geometry, normals, diffuse pigment and rigid joint movement | [fauna.bin](assets/fauna/fauna.bin) |
| Camera encounter | [JumpScares.blend](tools/horror/JumpScares.blend) | Triangle geometry, pigment, emission, hue and sampled transforms including scale | [scares.bin](assets/horror/scares.bin) |

**Watch the numbering.** All three tables below use the game's one-based selection numbers. Blender custom ID properties, array indices, zero-padded sound files and shader branches start at zero. Hero 01 has `hr_id = 0`. Wildlife 28 has `fauna_species = 27`. Scare 26 has `scare_id = 25`. Renaming a display label cannot change that association.

The commands below are for Bash on Ubuntu from the repository root, with Blender on your path. On another desktop use the same Blender version and replace `blender` with the executable path in your shell. The C++ checks below use a Linux compiler. The [build instructions](06-Build-TheGame-.md) cover the game separately. Create a clean working folder before the exercises.

```sh
mkdir -p Build/work/art
cp tools/heroes/Players.blend Build/work/art/Players.blend
cp tools/fauna/Fauna.blend Build/work/art/Fauna.blend
cp tools/horror/JumpScares.blend Build/work/art/JumpScares.blend
```

Only copy the files at the beginning of a new exercise. Repeating those commands replaces work in the destination. Save dated revisions outside the build directory before cleaning or changing branches.

## Heroes

[![All 33 playable characters in the Blender portrait studio](docs/Roster.jpg)](docs/Roster.jpg)

*Blender portrait plate from v0.2.0. The poses and object counts refer to the original scenes.*

**Reading the portraits.** Compare the large shapes before the trim. Cindercrest and Volta both have a bright outline. One opens a fan of armor plates while the other folds smaller wings behind larger ones. The difference has to remain visible from behind, in night vision and with the overhead camera squeezed against furniture. Try looking at just the dark outline, then recovering one accent on a weapon or eye. Check this again on a tiny hero at 50% size.

**A production inventory.** The two counts are mesh objects carrying `hr_part` and ornaments carrying `hr_charm` in the supplied Blender scenes. Folded and deployed variants can occupy the same runtime slot. The counts measure editing workload. The number drawn at once varies by pose. The last column identifies the hero's musical theme and tempo. Select a hero in **Characters** to audition it.

### Kaiju

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 01 **Cindercrest** · crested titan | 303 / 20 | Separate the two fans of mineral plates. Keep the rising vent plume clear of tail and feet. Listen for claw impacts under the roar. | Footprints in Basalt · 96 |
| 03 **Mireglass** · venom mantis | 253 / 24 | Plant the four walking legs while the raptorial pair crosses into an X. Offset the rear wingbeat and preserve the bright toxin chambers. | The Hidden Blade · 113 |
| 04 **Kestrel** · masked hunter | 137 / 28 | Read the beak and mask in silhouette. Check blade rotation against the opposing metallic rings before adding feather detail. | Bank Shot · 124 |
| 09 **Tidelock** · reef guardian | 216 / 20 | Use the unequal claws to show anticipation. Offset the eight leg chains. Water beads should break from the two rear siphons in sequence. | Reef at High Water · 93 |
| 10 **Volta** · storm moth | 187 / 24 | Watch both faces of the eyespots in a bank. Stagger the smaller wings and let the antennae snap apart before the thunder tail. | Static Wings · 142 |

### Cthulhu Creature

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 07 **Vesper** · spectral warden | 198 / 15 | Let the face move inside a stable cowl. Delay the clappers under the bells. Check the broken dial against the collapsing chord. | Lavender Veil · 78 |
| 19 **Orryx** · abyssal squid | 233 / 20 | Follow one row of suckers inside a curling arm. Ten arms should retain a readable center even during the submerged growl. | Midnight Trench · 70 |
| 20 **Helix** · ancient nautilus | 121 / 25 | Follow the two shell spirals from the side. Keep stripes flush, then isolate the pearl on its advancing stalk against each tap. | Shell Staircase · 84 |
| 21 **Argus** · many-eyed oracle | 139 / 15 | Read the central eye first. Delay the smaller pinion blinks and bring separate pitches together at convergence. | The Watchful Choir · 82 |

### Robot

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 02 **Relay** · cybernetic marksman | 168 / 20 | Track the three rail slides as they separate. The paired jets telescope from one back cartridge. Time the capacitor bursts against recoil. | Burst Packet · 132 |
| 08 **Axle** · wheel sentinel | 124 / 25 | Follow one tread block around the single drive wheel. A bouncing suspension must leave its contact legible under the ratchet sound. | Freewheel · 128 |
| 11 **Flux** · magnetic drone | 97 / 30 | Counter-rotate the gyroscope against the field coils. The pole shoes should clear both rails before the sweep reaches its peak. | Pole Reversal · 119 |
| 12 **Suture** · surgical automaton | 114 / 20 | Keep the sterilizer level when knees flex. Let upper scalpels lead lower clamps, with a separate click before the blade tone. | Needlepoint · 109 |

### Fantasy Creature

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 05 **Solwing** · sunfire drake | 183 / 24 | Lead the copper wing with the shoulder, then elbow, wrist, quills. The outer tips lag. Let the flame continue under the wingbeat. | The Sky Opens · 104 |
| 13 **Ashplume** · phoenix | 125 / 28 | Separate long primaries from short coverts. Lift the wrist before the feather tips and match the final rise to the bell fan. | Second Sunrise · 116 |
| 14 **Trice** · three-headed hound | 115 / 32 | Keep all three muzzles distinct at full extension. Offset jaw closures so the triple snap remains countable. | Three at the Gate · 118 |
| 15 **Zephyr** · winged horse | 128 / 24 | Pair opposite fore and hind limbs. Reverse the bend at hocks and wrists. Tuck before the airborne kick and keep two hoof attacks distinct. | Past the Cloudline · 122 |

### War Marine

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 06 **Quarry** · excavation mech | 283 / 24 | Keep the duct and rotor axes coincident. Mark the tips so opposing spin survives a small thumbnail. Separate tread clank from drill pressure. | Steel and Shale · 88 |
| 16 **Bastion** · tracked tank | 175 / 28 | Track a pad through the return run and around each idler. Let the barrel recoil once before successive shell sounds. | Treads at Dawn · 100 |
| 17 **Skimmer** · missile hovercraft | 169 / 32 | Show a gap through each propeller duct. Compare the blade sweep against the quieter air cushion and bubbling wake. | Whitecaps · 130 |
| 18 **Osprey** · tiltrotor gunship | 97 / 24 | Set blade pitch independently of nacelle tilt. Check a three-blade silhouette at low frame rates against chopped rotor wash. | Spinning Horizon · 136 |

### Aliens

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 22 **Spindle** · quilled stalker | 93 / 16 | Fan the luminous plates like vanes while the smaller arms fold in. Keep the quill rattle separate from the volley. | Needle Rain · 126 |
| 23 **Auralis** · void manta | 118 / 20 | Pass the stroke down each leading edge toward the trailing tip. Curl the two lobes forward on charge as the harmonics rise. | The Space Between Tides · 76 |
| 24 **Prism** · crystal tripod | 101 / 24 | Offset three leg cycles and turn the feet into rotors. Keep the central diffraction iris free to spin over the crystal taps. | Scatterlight · 112 |
| 25 **Riftjaw** · burrowing wyrm | 128 / 16 | Move a wave through the plated trunk. Open the dorsal fans on lift. Use the sharp jaw snap to separate grinding from rupture. | Below the Tile · 92 |

### Ghost

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 26 **Pall** · hooded reaper | 106 / 18 | Overlap the cloak flutes but vary their lag. The hem should follow the hips on lift and reopen before the scythe sweep ends. | Quiet Harvest · 74 |
| 27 **Lucerna** · lantern spirit | 128 / 24 | Frame the lantern in negative space. Keep individual drifting flames distinct enough to follow through the bell pattern. | Wick and Window · 91 |
| 28 **Hollow** · headless knight | 93 / 30 | Preserve the empty neck between body and floating crown. Read the flame separately from the shield edge and hoofbeat rhythm. | Rider Without a Shadow · 106 |
| 29 **Jinx** · haunted jester | 111 / 18 | Open cards into two visible airfoils. Set the bell peaks against the deliberately uneven music-box phrase. | Joker at the Hinge · 126 |

### House Pet

| Hero | Body / ornaments | Design and motion review | Theme · BPM |
|---|---|---|---|
| 30 **Biscuit** · welsh corgi | 117 / 20 | Keep corgi stance short and the ducted rescue rotors clear of the ears. Couple jaw, muzzle and tongue to the bark. | Short Legs, Long Way · 134 |
| 31 **Domino** · tuxedo cat | 147 / 25 | Check tuxedo markings and whisker roots in profile. Inspect each flight feather, then match the three claw gestures. | White Gloves at Midnight · 101 |
| 32 **Taiga** · siberian husky | 139 / 30 | Maintain the husky chest ruff below the rotating jaw. Spread the ice blades without masking the muzzle in the answering howl. | Snowbound Sprint · 128 |
| 33 **Mochi** · calico cat | 160 / 20 | Let the spool lead the winding pink yarn. Anchor the base of the tail and delay the tip against the curling mew. | One More Loop · 108 |

## Hero workshop

### How the hero reaches the screen

**UE5 Rebuild** · Start with the [live pose](UE5/Source/HouseRunner/Private/Game/beast.cpp) and [insignia](UE5/Source/HouseRunner/Private/Game/insignia.cpp). In [copyRig](UE5/Source/HouseRunner/Private/Game/CharacterExport.cpp), follow the center of a crest plate relative to the root. A source metre becomes 1,000 Unreal centimetres in this miniature apartment. The conversion reflects Y. Apply it a second time and a feature can end up on the opposite side. Compare the same part in flight, on a wall and at rest.

Open [Cindercrest's body](UE5/Content/HouseRunner/Characters/Heroes/SM_00_Cindercrest.uasset) and [accessories](UE5/Content/HouseRunner/Characters/Heroes/SM_00_Cindercrest_Accessories.uasset) together. A floating ornament in the accessory mesh can be perfectly well placed during Titan surge. The hero's rig receives a pose from play each frame. Motion slots from 1024 up address the keyed ornaments. Use the [offset exercise](#unreal-editor) before changing a reference pose.

**Blender workshop** · Follow the same gesture back to the Blender scene and compact bank below.

The body starts with the pose and surface normal in [Beast::update](src/beast.cpp). A planted foot, a wall grip, a takeoff and a slide under a shelf each change the available space. The live rig computes the resulting positions, including recoil, gaze and clearance. The [pose capture tool](tools/heroes/capture.cpp) samples representative actions. [build.py](tools/heroes/build.py) reconstructs those instances as editable Blender objects with animation curves. The return trip through [export.py](tools/heroes/export.py) sends carefully selected corrections back to [Insignia::apply](src/insignia.cpp). This lets a gesture survive a change of pose.

The hero's local axes are **X right, Y forward, Z up**. One scene unit is one millimetre at normal size. The native renderer multiplies each authoring millimetre by 0.001 and the chosen body scale. Its axes follow the hero on a wall. An upward authoring offset therefore lifts a fin away from the hero's local support surface.

Each scene has a Body collection, Deployed parts, a trait ornament collection and Studio. The orthographic portrait camera looks toward the body from the front and side. A warm key shows the forms, a cool fill keeps the shadow side legible and a cool rear edge separates the outline from the dark background. Use **View → Cameras → Active Camera** or Numpad 0. Check the model from the gameplay side too.

### Rebuilding the silhouette

The [workshop profiles](tools/heroes/workshop.py) and [live vertex shader](shaders/beast.vert) share seven starting forms. Each Blender profile uses 20 points around each of 11 latitude rings plus two poles. The generator stretches the profile along three local axes and orients the piece in a moving frame. A single claw can reuse the same profile as a much larger curved horn.

| ID | Profile | How to block a replacement |
|---|---|---|
| 0 | Orb | Scale a sphere for soft masses, eye globes or a shoulder joint. Keep the origin at its center. |
| 1 | Point | Narrow the positive Z end. Use the thicker base to conceal a seam at a crest or tooth root. |
| 2 | Claw | Combine a strong taper with a bow in local Y. Rotate the whole axis to set the hook direction. |
| 3 | Armor | Broaden the sphere toward a rounded box. Overlap plates slightly at rest, then inspect the open joint. |
| 4 | Rim | Push the middle out along Z and flare the ends. Fit separate pieces around housings or shell sections. |
| 5 | Fin | Combine a shallow bend with a lighter taper. Overlap a sequence for wing or blade coverage. |
| 6 | Hook | Increase the bow beyond the claw profile. Test the inner curve against nearby geometry. |

The base data are linked across many objects. For a Blender-only experiment, select the piece and choose **Object → Relations → Make Single User → Object & Data** before entering Edit Mode. A sculpt on a profile stays in that scene. To change the shipped profile itself, match its deformation in both the workshop and shader. To add or remove body sections, change the corresponding native rig, then capture again. A shader patch alone leaves the Blender reference behind.

| Native source | Which parts to look for |
|---|---|
| [beast.cpp](src/beast.cpp), [rig.hpp](src/rig.hpp) | Shared pose, frame construction, Cindercrest and rig helpers |
| [mechs.cpp](src/mechs.cpp), [wilds.cpp](src/wilds.cpp) | Relay, Kestrel, Quarry, Mireglass and Solwing |
| [arcane.cpp](src/arcane.cpp), [flight.cpp](src/flight.cpp) | Vesper, Tidelock, Volta and deployment hardware for early heroes |
| [forge.cpp](src/forge.cpp) | Axle and the second group from Flux through Argus |
| [visitors.cpp](src/visitors.cpp) | Four Aliens, four Ghosts and four House Pets |

### Timing sheet

Use the Scene selector to choose a numbered hero, then scrub the Timeline at 12 frames per second. Each scene contains 120 study frames. In the game, a primary releases when the player lets go and its charge time depends on the hero. The Timeline shows the shape of that motion.

| Frames | Pose to inspect | What drives it in play |
|---|---|---|
| 1–12 | Idle and breathing. Compare clearance at both extremes. | Native rig and frame-1 design offsets |
| 13–24 | Three strides. Follow a planted foot or a tread link. | Speed and stance |
| 25–32 | Takeoff, rise, fall, landing | Contact and vertical velocity |
| 33–44 | Charge and release | Primary input, charge and recoil |
| 45–52 | Secondary | Secondary recoil |
| 53–64 | Ultimate | Native pose plus a one-second Blender correction |
| 65–80 | Deploy and climb | Flight blend and available clearance |
| 81–96 | Hover | Flight blend and hover state |
| 97–120 | Trait and ornament loop | Two-second loop while the trait is active |

### Exercise 1 · Recolor a crest and strengthen Shockwave

1. Open the working copy of Players. Select **01 Cindercrest**, frame 1. Choose a crest piece under Body. Record its `hr_part`, the mesh's `hr_profile` and its original color. The pair of numbers identifies the correct live part, even when a flight variant reuses that slot.
2. Change **Object Properties → Viewport Display → Color** and inspect it under both Studio lights and solid object-color display. The exporter compares that value against `hr_base`. Editing a material node alone leaves the exported tint unchanged.
3. Open **Transform → Delta Transform** and the Graph Editor. Keep the base key on frame 1. On a neutral crest, try Delta Location Z at 0 on frame 53, −0.15 mm at 56, +0.30 mm at 57, +0.08 mm at 60 and 0 at 65. If keys already exist, add those values to the original curve. Key each changed channel. Do the same operation on neighboring overlapping pieces when a gap opens.
4. The authored ultimate has three principal beats at 56, 57 and 60. [ultimate.py](tools/heroes/ultimate.py) attenuates movement near the floor with a smooth height weight and increases lift toward outer tips. Keep the feet neutral. At runtime the final sample blends back to the unmodified live pose. Key 65 controls the approach in Blender. Only frames 53–64 enter the ultimate data.
5. For an always-on body change, shift the base and all related keys consistently. Delta Location exports a difference from frame 1. Delta Scale exports a ratio to frame 1. With both animations active, locations add and scale factors multiply. For example, a base axis of 1.1, a relative ultimate of 1.2 and a relative trait of 0.9 yield 1.188. Keep scales positive.
6. Save the working copy and use the export checks below. In the game open **C**, choose Cindercrest and preview **X**. In Exploration combine the trait with an ultimate on the floor, on a wall and in flight. The pose change is cosmetic. The damage event still uses game logic.

### Exercise 2 · Build a readable class ornament

On frame 97, open the keyed ornament collection. [insignia.py](tools/heroes/insignia.py) builds outward shards for Kaiju, lidless eyes for Cthulhu creatures, clock teeth for Robots, stellar seeds for Fantasy creatures, overlapping shields for War Marines, refraction blades for Aliens, drifting spirits for Ghosts and paw pads for House Pets.

Duplicate a charm, preserve the mesh's `hr_profile`, give it a distinct `hr_charm` within the set and keep `hr_finish` between 0.04 and 7. A finish above 1 glows. Use ordinary location, quaternion rotation and scale keys on this unparented object, without constraints. Key a small rise over the front of the orbit. Put the closing pose for frame 97 at 121. The engine blends 120 back to 97. Keep successive quaternion signs consistent and check the loop in slow motion.

The bank accepts 1–128 charms per hero. Position components must stay within ±24 mm and scale components above 0.00001 and at most 20. Keep the overall ring comfortably inside the validator's 24 mm radius. A huge charm can satisfy component limits while crossing the camera. For body highlights during the trait, use Delta Scale over 97–120 and check that unrelated actions remain unchanged. Ordinary body rotation keys are study poses. Use the native rig for a new live joint rotation.

### Export and check heroes

```sh
blender -b Build/work/art/Players.blend --python-exit-code 1 \
  --python tools/heroes/export.py -- Build/work/art/insignia.bin
g++ -std=c++17 -O2 -Isrc tools/heroes/validate.cpp src/insignia.cpp \
  -o Build/work/art/validate
Build/work/art/validate Build/work/art/insignia.bin
g++ -std=c++17 -O2 -Isrc tools/heroes/actions.cpp src/insignia.cpp \
  src/beast.cpp src/mechs.cpp src/wilds.cpp src/arcane.cpp src/flight.cpp \
  src/forge.cpp src/visitors.cpp -o Build/work/art/actions
Build/work/art/actions Build/work/art/insignia.bin
```

For a new native body, recapture all original poses into a **different scene file**. Compare that generated file before migrating your own artistic edits. These commands rebuild the studio from source and leave the working copy untouched.

```sh
g++ -std=c++17 -O2 -Isrc tools/heroes/capture.cpp src/beast.cpp \
  src/mechs.cpp src/wilds.cpp src/arcane.cpp src/flight.cpp \
  src/forge.cpp src/visitors.cpp -o Build/work/art/capture
Build/work/art/capture Build/work/art/poses.bin
blender -b --factory-startup --python-exit-code 1 \
  --python tools/heroes/build.py -- Build/work/art/poses.bin \
  Build/work/art/Regenerated.blend Build/work/art/regenerated.bin
blender -b Build/work/art/Regenerated.blend --python-exit-code 1 \
  --python tools/heroes/compare.py -- Build/work/art/poses.bin
```

For a genuinely new roster slot, coordinate [roster.hpp](src/roster.hpp), [attack hints](src/attack_hints.hpp), [damage patterns](src/damage.cpp), [skill icons](src/skill_icons.hpp), movement, hero audio, music and test fixtures. Keep the names in the Blender bank aligned with the ordered C++ roster. A duplicated scene alone cannot add a playable entry.

## Wildlife

[![All forty wildlife designs, with each specimen framed independently](docs/HouseRunner-Fauna.jpg)](docs/HouseRunner-Fauna.jpg)

*Wildlife plate from v0.2.0. The lengths, part counts and triangles in the table describe the source bank.*

The gallery frames each animal separately so that the smallest flea remains visible. Use the runtime lengths below to compare size. A 155 mm brown rat and a 6 mm cat flea should feel dramatically different on the same tabletop. Counts come from the shipped mesh bank. The links play or download the **attack** sample for each animal.

| Opponent · attack audio | Length | Rigid parts | Triangles | What to inspect in motion |
|---|---:|---:|---:|---|
| [01 Carpenter ant](assets/fauna/wav/00_attack.wav) | 15 mm | 19 | 3,552 | Read the two feelers separately. Alternate the three-foot contacts and check both mandibles over the head. |
| [02 German cockroach](assets/fauna/wav/01_attack.wav) | 22 mm | 19 | 3,768 | Keep the low abdomen clear of the floor. A fast shuffle still needs a stable turn at the thorax. |
| [03 Silverfish](assets/fauna/wav/02_attack.wav) | 17 mm | 25 | 5,930 | Scrub the taper of the back plates. Keep their overlap on each side of the weave. |
| [04 Earwig](assets/fauna/wav/03_attack.wav) | 21 mm | 21 | 3,176 | Rotate each rear forceps from its base. Save a readable gap before the two-part pinch. |
| [05 House centipede](assets/fauna/wav/04_attack.wav) | 43 mm | 80 | 13,540 | Follow one traveling ripple across 15 leg pairs. Check planted shins through the bend. |
| [06 Pill bug](assets/fauna/wav/05_attack.wav) | 19 mm | 39 | 6,256 | Curl the overlapping plates without opening daylight through the shell. Follow the first grounded point through the roll. |
| [07 Carpet beetle](assets/fauna/wav/06_attack.wav) | 12 mm | 19 | 4,392 | Leave a pause between foot groups. The abdomen should settle before the next short burst. |
| [08 House cricket](assets/fauna/wav/07_attack.wav) | 28 mm | 19 | 3,640 | Check the compressed rear legs at takeoff. Inspect the air gap beneath the feet and both parts of the landing. |
| [09 Jumping spider](assets/fauna/wav/08_attack.wav) | 15 mm | 21 | 4,772 | Read the front eye cluster before the crouch. Freeze the view at maximum lift to check the extended legs. |
| [10 Cellar spider](assets/fauna/wav/09_attack.wav) | 15 mm | 21 | 4,724 | Separate the long leg and shin pivots. Watch the thin feet during the cast and keep clear space for the silk effect. |
| [11 Cobweb spider](assets/fauna/wav/10_attack.wav) | 17 mm | 21 | 4,964 | Check eight leg roots over the abdomen. Keep both pincers legible against the web. |
| [12 Housefly](assets/fauna/wav/11_attack.wav) | 13 mm | 19 | 4,108 | Match paired wing hinges and inspect the banking silhouette edge-on. |
| [13 Mosquito](assets/fauna/wav/12_attack.wav) | 12 mm | 19 | 3,368 | Keep the proboscis readable at the end of a dive. Avoid burying it in the forelegs. |
| [14 Yellowjacket](assets/fauna/wav/13_attack.wav) | 24 mm | 21 | 4,472 | Contrast the narrow thorax with the abdomen. Hold the attack line before tilting away. |
| [15 Clothes moth](assets/fauna/wav/14_attack.wav) | 15 mm | 19 | 4,888 | Use the broad wings as the dominant shape. Check the feelers against the leading edges on the upstroke. |
| [16 Fruit fly](assets/fauna/wav/15_attack.wav) | 9 mm | 19 | 4,204 | Use paired wings and a compact body. Keep the leg tips visible as the body changes heading. |
| [17 House mouse](assets/fauna/wav/16_attack.wav) | 89 mm | 33 | 7,304 | Compare mobile ears and whiskers against a steadier skull. Watch the toe plant and trailing tail. |
| [18 Brown rat](assets/fauna/wav/17_attack.wav) | 155 mm | 33 | 7,304 | Stage the jaw ahead of the long back. Inspect each tail joint through the lunge and the return. |
| [19 House gecko](assets/fauna/wav/18_attack.wav) | 66 mm | 29 | 10,448 | Keep the toes spread and the head still enough for the quick tongue action to read. Carry the tail bands around bends. |
| [20 Common house shrew](assets/fauna/wav/19_attack.wav) | 75 mm | 29 | 6,664 | Scrub both jaw closures at separate phases. Keep whiskers and ears clear at each extreme. |
| [21 Fire ant](assets/fauna/wav/20_attack.wav) | 8 mm | 19 | 4,352 | Preserve the waist as the thorax turns. Confirm separate mandible arcs on the tiny head. |
| [22 Bed bug](assets/fauna/wav/21_attack.wav) | 8 mm | 17 | 8,240 | Use a low, broad abdomen and a small head. Avoid raising the legs above the silhouette while stalking. |
| [23 Cat flea](assets/fauna/wav/22_attack.wav) | 6 mm | 15 | 4,848 | Load the rear femur before extending the tibia. Check the folded pose from the side. |
| [24 Termite soldier](assets/fauna/wav/23_attack.wav) | 13 mm | 19 | 4,372 | Separate the large mandibles at anticipation and keep their tips aligned at lock. |
| [25 Stink bug](assets/fauna/wav/24_attack.wav) | 17 mm | 17 | 3,396 | Preserve a broad outline across the thorax. Check side steps before the narrow spray. |
| [26 Scorpion](assets/fauna/wav/25_attack.wav) | 59 mm | 33 | 5,968 | Curl the six tail links in order. Give each pedipalp its own closing claw and inspect the barb at full reach. |
| [27 Wolf spider](assets/fauna/wav/26_attack.wav) | 24 mm | 21 | 6,696 | Read the long stride against the compact abdomen. Keep the feet out of the head's path as they fold. |
| [28 Black widow](assets/fauna/wav/27_attack.wav) | 16 mm | 21 | 7,056 | Keep the contrasting abdominal marking visible between the hind legs as the body turns on silk. |
| [29 Green mantis](assets/fauna/wav/28_attack.wav) | 62 mm | 19 | 3,424 | Rotate coxa and raptorial femur separately. Offset the blade-like forelimbs in the clasp. |
| [30 Millipede](assets/fauna/wav/29_attack.wav) | 48 mm | 72 | 12,212 | Check all 23 segments and paired leg fans along the inside of a curl, where intersections are easiest to miss. |
| [31 House slug](assets/fauna/wav/30_attack.wav) | 44 mm | 20 | 7,740 | Follow a wave through the 14 soft-body sections. Let the sensory stalks lag the head. |
| [32 Garden snail](assets/fauna/wav/31_attack.wav) | 38 mm | 20 | 13,220 | Keep the spiral shell on the mantle while the segmented foot travels underneath. |
| [33 Ladybird](assets/fauna/wav/32_attack.wav) | 10 mm | 21 | 5,408 | Lift the hard wing covers before opening the flight wings. Let the pair fold separately during the ram. |
| [34 Lacewing](assets/fauna/wav/33_attack.wav) | 18 mm | 21 | 4,668 | Read a delicate paired wing silhouette at both crossings of the bank. Check the scissor jaws at contact. |
| [35 Honey bee](assets/fauna/wav/34_attack.wav) | 16 mm | 19 | 7,620 | Separate the rounded abdomen from the rear legs in profile. Keep a continuous line through the hooked dive. |
| [36 Drain fly](assets/fauna/wav/35_attack.wav) | 7 mm | 19 | 7,256 | Open the wings against the small thorax. Check clearance on the lowest sweep. |
| [37 Pantry moth](assets/fauna/wav/36_attack.wav) | 14 mm | 19 | 4,972 | Watch the paired wings above the abdomen. Preserve a broad shadow shape as the body rises. |
| [38 Paper wasp](assets/fauna/wav/37_attack.wav) | 26 mm | 21 | 4,844 | Keep the long legs clear of the narrow waist. Check the whole body on the follow-through. |
| [39 Field mouse](assets/fauna/wav/38_attack.wav) | 85 mm | 33 | 5,576 | Check each of the 14 tail links through a reversal. Keep the toes planted during the opposing shoulder motion. |
| [40 Dwarf hamster](assets/fauna/wav/39_attack.wav) | 93 mm | 19 | 5,248 | Read the short tail tuft and two full cheek pouches before detailing the whiskers. Keep the jaw free to close. |

## Wildlife workshop

### Follow one foreleg through the UE5 rig

The mantis entry is 29 on the plate, 28 in the wildlife bank and 61 in the [combined cast](UE5/Content/HouseRunner/Characters/Wildlife). The **Attack** button is 5. Its clip index is 4. Pick a foreleg label in **Bind Pose**. For joint `j` of `N` joints, find its first attack sample at `(4 × 16) × N + j` and the next one `N` rows farther on. The six clips each have 16 samples. The [pose reader](UE5/Source/HouseRunner/Private/RunnerCharacters.cpp) wraps from the last sample to the first and interpolates rigid motion with dual quaternions.

Rotate the specimen and compare **Alert**, **Attack** and **Hurt**. Check the claw at the joint as well as at the tip. A point attached to the wrong part can look plausible in one frame. A one-frame slip at the loop boundary suggests checking the last-to-first pair before adjusting the pivot. The following Blender exercise uses the original object hierarchy.

### Build the hierarchy around contact

Open the copied Fauna file. Each numbered collection contains an Empty with `fauna_species` and a hierarchy of articulated objects. An Empty is a transform without a rendered surface. The exporter subtracts its world placement, so the lineup of animals disappears from the exported scene. The nose faces **+X**, the animal's left is **+Y**, up is **+Z**, and ground is **Z = 0**. One unit is approximately a body length. The renderer multiplies by the species length from [fauna.hpp](src/fauna.hpp).

Start with the thorax or trunk. Place origins at pivots, from the shoulder outward. For a rigid shin, adjust vertices in Edit Mode so the origin stays on the knee. Keep each moving segment separate and apply scale before keying. Parent details with Keep Transform to the part that carries them. A feeler under Head follows a turn. The same feeler under the top Empty appears to detach. Copy a shared material before changing one animal's **Material → Viewport Display → Color**.

The [generator](tools/fauna/build.py) combines [invertebrates](tools/fauna/invertebrates.py), [vertebrates](tools/fauna/vertebrates.py) and [the second collection](tools/fauna/neighbours.py). Inspect the two-link limb construction for mice or the phase offsets between centipede legs before adding keys. A two-link chain can only reach a foot whose distance from the hip is between the absolute difference and the sum of the link lengths. If you lengthen the shin, recheck both the fully folded knee and the most extended stance. Adjust the foot target before hiding a bad reach with a stretched object.

### Six actions, one timing contract

| Clip and guide key | Frames exported | Closing key | Review |
|---|---|---|---|
| Rest · 1 | 1–16 | 17 | Small changes in feelers, ears or breath establish life without a false attack. |
| Patrol · 2 | 18–33 | 34 | Identify a planted foot and check it through the support phase. |
| Alert · 3 | 35–50 | 51 | Orient the face or front legs toward the stimulus. |
| Chase · 4 | 52–67 | 68 | Open the stride or wing stroke. Check clearance under the lowest extremity. |
| Attack · 5 | 69–84 | 85 | Preserve the readable windup and the precise contact pose. |
| Hurt · 6 | 86–101 | 102 | Show the recoil, then return to a useful stance. |

Each clip contributes 16 samples. The closing key helps the author interpolate toward the first pose without storing the endpoint twice. The [renderer](src/fauna_render.cpp) stores rigid transforms as dual quaternions and blends adjacent samples. A clean pair of endpoints can still hide a toe dipping below the floor between keys. Review at half speed from the side.

**Exercise 3 · Green mantis.** Find collection 28, game entry 29. Select the left and right coxa and raptorial femur objects. Scrub 69–85. Hold a clear opening at 69, draw the forelimbs back, close near 78 and let them separate again before the closing pose. Preserve the head aim. For a cosmetic barb, parent a small separate mesh at the inner forelimb, with applied scale and a duplicate material. Watch for overlap on both sides of the clasp.

Most enemies reach game contact at normalized phase **0.56**. In the attack range that corresponds to 69 + 16 × 0.56 = **77.96**. The common house shrew uses **0.43 and 0.85**, near frames 75.88 and 82.60, with the second gameplay check 155 ms after the first. [Fauna::think](src/fauna.cpp) maps windup time to the clip. A longer preparation in Blender alone will visually miss the damage check. Coordinate any timing change with the gameplay programmer.

### Export and check wildlife

The [exporter](tools/fauna/export_fauna.py) evaluates geometry, normals and diffuse material slots at frame 1. It samples each mesh's transform relative to its species root. Each vertex belongs to one part. Use 1–128 parts per animal. Remove shear, reflected transforms and animated scale. Animated mesh modifiers, shape-key deformation, texture nodes and skin weights need a different export path. The validator checks finite values, unit normals, rigid matrices, indices, uniqueness of clips and floor clearance.

```sh
blender -b Build/work/art/Fauna.blend --python-exit-code 1 \
  --python tools/fauna/export_fauna.py -- Build/work/art/fauna.bin
blender -b --factory-startup --python-exit-code 1 \
  --python tools/fauna/validate_fauna.py -- Build/work/art/fauna.bin
```

To regenerate the original geometry from scripts for comparison, use a separate output directory.

```sh
blender -b --factory-startup --python-exit-code 1 \
  --python tools/fauna/build.py -- Build/work/art/regenerated-fauna
```

After installing a verified bank, use **G**, select the mantis and press **5**. Inspect the model from the side and front. The guide is an isolated performance. Test a real attack in the room to verify its actual windup, contact and recovery.

## Apparitions

**Close-up horror imagery follows.** [Skip to sound design](#sound-design) or [Unreal Editor](#unreal-editor).

[![Thirty jump-scare characters at the first lunge, as drawn by HouseRunner](tools/horror/JumpScares.jpg)](tools/horror/JumpScares.jpg)

*First lunge in the v0.2.0 OpenGL renderer. The sound links follow the original family numbering. Raven's stinger is still number 25 on disk.*

The first two families share facial and upper-body construction. Many rigs end around the shoulders so the artist can spend geometry on a face, hair, hands and foreground props. A camera close-up can use a partial body. A walking conversion will need new anatomy below the crop. The last ten build their own nonhuman shapes. Each row links to a stereo stinger and identifies a moving form, an effect composited around it and an audio gesture.

### Specters

| Encounter · sound | Parts | Moving silhouette | Screen motif | Audio construction |
|---|---:|---|---|---|
| [01 Shroud Widow](assets/horror/sounds/00.wav) | 15 | Hook, torn veil and reaching hand | Radial silk | Close breath crosses a high voice, then a lower reply travels back. |
| [02 Bell Wraith](assets/horror/sounds/01.wav) | 7 | Tolling bells beside the cranium | Expanding pressure rings | Offset 171 and 179 Hz metallic attacks for a slow beat. |
| [03 Hollow Bride](assets/horror/sounds/02.wav) | 7 | Torn veil and trailing locks | Striped wedding gauze | A three-pitch vowel cluster breaks into fragments. |
| [04 Frost Mourner](assets/horror/sounds/03.wav) | 9 | Mandible, long sleeves and fingers | Frost contour and glints | Two showers of brittle shards bracket a high sliding voice. |
| [05 Moth Oracle](assets/horror/sounds/04.wav) | 8 | Paired oracle wings | Scales spiraling away | A dozen brushes widen their spacing before the pulsing call. |
| [06 Candle Saint](assets/horror/sounds/05.wav) | 12 | Candle flames above the skull | Heat distortion | A low invocation climbs through filtered breath into rattle. |
| [07 The Drowned](assets/horror/sounds/06.wav) | 21 | Gill fans and tongue | Rippling caustics | Bubbles mask the onset, leaving a submerged vocal contour. |
| [08 Ash Child](assets/horror/sounds/07.wav) | 11 | Hair, sleeves and outstretched hands | Ash and rising embers | Short rising calls alternate sides before the bright peak. |
| [09 Mirror Twins](assets/horror/sounds/08.wav) | 15 | Twin crania with moving jaws | Split reflection | Separate the paired glides in pitch and cross their pans. |
| [10 Whisper Choir](assets/horror/sounds/09.wav) | 15 | Whispering masks and torn veil | Horizontal choral ripples | Eleven staggered parts enter in 10 ms steps at each contact. |

### Undead

| Encounter · sound | Parts | Moving silhouette | Screen motif | Audio construction |
|---|---:|---|---|---|
| [11 Jawless Porter](assets/horror/sounds/10.wav) | 8 | Exposed head between reaching arms | Dripping shadows | A low broken voice sits over liquid movement and a final tap. |
| [12 Rot Gardener](assets/horror/sounds/11.wav) | 9 | Seed runners and tongue | Twisting roots | Brush and dry rattle lead to an isolated metal ring. |
| [13 Sewer Diver](assets/horror/sounds/12.wav) | 5 | Hoses framing the face | Distorting circular lens | A low 96 Hz metal resonance anchors bubbles and dark vowels. |
| [14 Spore Host](assets/horror/sounds/13.wav) | 10 | Pulsing pustules | Three scales of drifting spores | Five brief phrases repeat a breath and bubble response. |
| [15 Stitch Nurse](assets/horror/sounds/14.wav) | 11 | Needle and raking fingers | Cross stitches | Six plucks lead into paired taps with bright metal tails. |
| [16 Rust Butcher](assets/horror/sounds/15.wav) | 6 | Cleaver and tongue | Slashing diagonal lines | A scrape opens onto two uneven metallic crashes. |
| [17 Black Marrow](assets/horror/sounds/16.wav) | 18 | Moving marrow cage | Ribbed concentric shadows | Four rattle and string attacks outline the low vocal arc. |
| [18 Lantern Eater](assets/horror/sounds/17.wav) | 5 | Swinging lantern chains | Bars and sparks | A high ring shatters into a descending call and liquid snap. |
| [19 Wire Grinner](assets/horror/sounds/18.wav) | 16 | Loose wires around the head | Shifting signal bands | Nine rising plucks introduce two rapid pitched runs. |
| [20 Bone Miller](assets/horror/sounds/19.wav) | 9 | Spinning bone wheel | Radial teeth | Irregular clusters of grinding taps follow a deep vowel. |

### Supernatural beasts

| Encounter · sound | Parts | Moving silhouette | Screen motif | Audio construction |
|---|---:|---|---|---|
| [21 Choir of Eyes](assets/horror/sounds/20.wav) | 18 | Central iris and eye stalks | Nerve-like net | Nine spaced voices cross the stereo field and collapse into bubbles. |
| [22 Antler Shade](assets/horror/sounds/21.wav) | 13 | Briar branches above the carapace | Forking branch silhouettes | Paired low and high knocks support a long low call. |
| [23 Veil Spider](assets/horror/sounds/22.wav) | 11 | Hanging legs and chelicerae | Taut web | Fourteen plucks precede a brush and two falling vocal bites. |
| [24 Wick Centipede](assets/horror/sounds/23.wav) | 22 | Flame rings and pincers | Ring of cinders | Seventy-four tiny taps build a crawling texture under the sweep. |
| [25 Maw Flower](assets/horror/sounds/24.wav) | 13 | Corolla around the mouth | Pointed sepals | Five overlapping voices and brushes open from side to side. |
| [26 Clockwork Raven](assets/horror/sounds/25.wav) | 4 | Knife-like primaries and lower bill | Escapement teeth | Nine alternating ticks at 42 ms spacing lead into two calls. |
| [27 The Mimic](assets/horror/sounds/26.wav) | 4 | Bait, coffer and hinged lid | Closing jaws | Three bright notes return as a warped vocal descent. |
| [28 Rift Squid](assets/horror/sounds/27.wav) | 11 | Moving siphons around a carapace | Rotating ink | Seven staggered pitch sweeps emerge from bubbling noise. |
| [29 Glass Serpent](assets/horror/sounds/28.wav) | 4 | Glass hood and recurved jaw | Split shards | Thirteen metal tones rise before a high-to-low fracture sweep. |
| [30 Eclipse King](assets/horror/sounds/29.wav) | 28 | Orrery and solar thorns | Expanding eclipse | A five-part chord crosses the stage over two metal impacts. |

## Lunge workshop

### Exercise 4 · Retiming Clockwork Raven

1. Open the working JumpScares scene. In the Outliner find **Clockwork Raven**, `scare_id = 25`. Use **View → Frame Selected** to isolate a wing. The rig faces **−Y**, with **Z up**. Switch to front and side views to check the beak's distance from the lens.
2. The top Empty only places the entire figure in the lineup. Edit the **camera lunge** child to change how the figure comes toward the viewer. Rotate the lower bill at its hinge. Leave knife-like primaries as separate parts if they need different timing.
3. Scrub frames 1–41. Frame 13 lands at 30% of the clip and frame 27 at 65%. For a visual anticipation experiment, delay a wing by one sample and keep the beak on the same contact. That offset is 1.45 / 40 = **36.25 ms**. Check whether the wing masks the profile at the next sample.
4. Set the root's three `hue` channels between 0 and 1. Use the material's viewport diffuse color for the base and its numeric `emission` custom property from 0 to 1 for luminous details. The builder uses a dark ink base, steel, ivory, rust and brass with selected bright accents. The light hue grades the final image separately.
5. Keep the complete sequence in frame. Put a hinge at the actual jaw or wing root before keying. Avoid crossing a zero scale or rotating a link by a near half-turn between neighboring samples. [horror.vert](shaders/horror.vert) mixes matrix rows. Opposite axes can cancel during interpolation, causing a flattened part or a failed normal transform.
6. Preserve exactly one root for each ID 0–29. [export.py](tools/horror/export.py) samples meshes at frame 1 and 41 sets of relative object transforms. The loader accepts up to 128 mesh parts, 200,000 indexed vertices and 400,000 triangles per entry. Save the edited scene, export to scratch and then follow [installation and review](#installation-and-review).

```sh
blender -b Build/work/art/JumpScares.blend --python-exit-code 1 \
  --python tools/horror/export.py -- Build/work/art/scares.bin
```

**Preserve manual edits.** The [original construction script](tools/horror/build.py) writes both its neighboring Blender project and the runtime bank in its source tree. Run it in a separate disposable copy when rebuilding the original silhouettes. Only the exporter above takes the custom destination shown.

### Composite and audio timing

**UE5 Rebuild** · [CaptureCharacterFrame](UE5/Source/HouseRunner/Private/Game/CharacterExport.cpp) chooses between the Field guide's preview age and the live scare clock. The guide divides elapsed time by 1.45 seconds. Live play uses 174 fixed steps. A 41-sample apparition clamps its phase to the ends and multiplies by 40. At 0.30 inspect sample 12 and at 0.65 inspect sample 26, both counted from zero. Preserve the affine axes so a stretched bill retains its shape.

The [studio](UE5/Source/HouseRunner/Private/RunnerCharacters.cpp) captures the model into a 2048 × 2048 HDR target. The [apparition shader](UE5/Shaders/Apparition.ush) emphasizes phases 0.31 and 0.65 and fades the image from 0.77. If the silhouette is on time and only the flash is early, check that envelope and the [palette](UE5/Source/HouseRunner/Private/Game/RunnerScareHues.inl) before moving a key. The [interface](UE5/Shaders/Interface.ush) composites the portrait separately from the room.

**OpenGL composite and timing sheet for v0.2.0**

[HorrorRender](src/horror_render.cpp) creates a separate color and depth target, capped at 2560 × 1080. The [surface shader](shaders/horror.frag) supplies highlights and surface variation. [horror_fx.frag](shaders/horror_fx.frag) then grades and composites the image with per-ID motifs, mist, split color channels and a dissolve. The room has already rendered and the interface draws later. The encounter has no gameplay collision.

| Event | Normalized time | Time from start | Edit here |
|---|---:|---:|---|
| First pose | 0 | 0 s | Blender frame 1 |
| First audio impact | 0.30 | 0.435 s | Blender frame 13 and audio frame 20,880 at 48 kHz |
| First compositing emphasis | 0.31 | 0.4495 s | First pulse in the effect shader |
| Second impact and visual emphasis | 0.65 | 0.9425 s | Blender frame 27 and audio frame 45,240 |
| Dissolve begins | 0.77 | 1.1165 s | Output alpha envelope |
| Closing pose | 1 | 1.45 s | Blender frame 41, end of the 69,600-frame sound |

The first visual emphasis peaks 14.5 ms after the first audio impact. Keep that small offset when comparing a new take. A changed lunge duration requires coordinated changes to the [scheduler](src/session.hpp), guide preview, shader timing, WAV length, mixer and timing tests.

## Sound design

**Audition and placement in v0.9.0.** Start with a low volume. Listen to a wildlife call in **Field guide** before trying to locate it in the room. The [guide](UE5/Source/HouseRunner/Private/Game/guide.cpp) asks for a preview. During play [the session](UE5/Source/HouseRunner/Private/RunnerSession.cpp) supplies the listener, animal positions and distances to the [spatial audio code](UE5/Source/HouseRunner/Private/RunnerAudioSpatial.cpp). A useful review separates a click in the clip from a change in level as you turn or move. The original sound design and source-bank exercises follow.

### Hero actions and score

The game synthesizes hero sounds in [HeroAudio](src/hero_audio.hpp) at 48 kHz. The 33 calibration rows set root resonance, contact and attack gains, charge and lift, beat rate, step spacing and tread level. Movement, shot and class gestures are distinct layers. The browser uses a separate preview voice. To compare two characters fairly, play the same event and leave the sliders fixed.

Try **Biscuit** and **Mochi**. Listen to the short interval between nail taps, then the pitch of the attack and the shape of the propulsion cue. Change one parameter in the corresponding calibration row, rebuild and compare the original and revised WAVs at the same loudness. For a different animal voice, separate the pitch slide from the resonant bands that shape the vowel. That keeps an upward inflection from moving the entire vocal character.

The 12 preview cases per hero cover charged primary, secondary, ultimate, jump, double jump, grip, flight, hover, charge, footsteps, tap and trait. The following creates an eight-second comparison per hero and a folder of individual two-second renders. Keep a new destination for each pass.

```sh
g++ -std=c++17 -O3 tools/audio/export_heroes.cpp src/audio.cpp \
  -o Build/work/art/export_heroes
Build/work/art/export_heroes Build/work/art/heroes.wav Build/work/art/hero-sounds
```

The separate [score](src/score.hpp) contains 33 character themes and 11 scene cues. A theme entry identifies its tonic, scale, swing and instruments. Three parallel 16-step strings control bass, arpeggio and drums. Preserve the length of every bar. For an arrangement test, remove a response note and make space for a noisy skill while leaving the effects bus at its original level. The full [composition notes](tools/audio/score_notes.md) list each key, the scene cue order and sampler times.

[Game::musicScene](src/soundtrack.cpp) selects the title, settings, opening, ambient, chase, surrounded or defeat cue. Calm play places eight bars of the equipped theme after 16 bars of room music. Both pursuit arrangements run at 144 BPM around E. A sixteenth takes about 104 ms at that tempo. Keeping the same pulse lets the music change intensity on the next subdivision. Test the transition with threats on one side and then opposite sides.

```sh
g++ -std=c++17 -O3 tests/score_test.cpp -o Build/work/art/score_test
Build/work/art/score_test
Build/work/art/score_test --themes Build/work/art/themes.wav
Build/work/art/score_test Build/work/art/scenes.wav
```

### Wildlife and horror banks

Wildlife has **160 mono, 48 kHz, signed PCM16** files. Each species has motion, alert, attack and hurt. Guide Rest, Patrol and Chase share the motion sound. The game applies positional panning and distance gain, so keep replacements centered and dry. Keep them below 0.85 s for the existing cadence. Compare [ant motion](assets/fauna/wav/00_motion.wav), [alert](assets/fauna/wav/00_alert.wav), [attack](assets/fauna/wav/00_attack.wav) and [hurt](assets/fauna/wav/00_hurt.wav). The motion uses groups of three closely spaced taps to suggest tripod contact. The [generator](tools/synthesize_fauna.py) adds a separate scrape and lower impact for the bite. For the centipede, many small paired taps travel in waves.

Apparitions have **30 stereo PCM16 files**, each 48 kHz and exactly 69,600 frames. [scares.py](tools/audio/scares.py) adds a reversed lead-in, an initial pulse and two timed strikes. The family-specific branch adds voices, taps, noise, metallic partials or bubbles. Stereo placement and reverberation are baked in. A second spatial panner in another engine can collapse or distort that motion.

For a reproducible Python pass, use an isolated Python 3.11 environment with NumPy and SciPy. The following regenerates just the black widow and the Raven. Omit the final option and number on each line to regenerate a complete bank.

```sh
python3 tools/synthesize_fauna.py Build/work/art/fauna-wav --species 27
python3 tools/audio/scares.py Build/work/art/horror-wav --id 25
```

The mixer separates Music, Sound FX and Jump scares. At a low monitoring volume, mute each path in turn. The first should leave footsteps, the second should leave the stinger and the third should leave the visual scare. Check a pause mid-stinger, then resume and finally leave the run. A silent single sample can indicate an incorrect channel count or header even when the other cues play. The [sound workshop](tools/audio/README.md) covers the event pool, four variations of each of 21 interface and game events, and further test commands.

## Unreal Editor

**Edit one saved rig in v0.9.0.** Work on a copy with play stopped. Use **Content → HouseRunner → Characters**. The [rig declaration](UE5/Source/HouseRunner/Public/RunnerRigData.h) gives the units for each field.

1. Open `Heroes/DA_00_Cindercrest`. Find one crest part under **Bind Pose** and record its index. Copy the original transform at the same index in **Joint Offsets**. Make a small translation along one local axis there. The reference pose is used to recover local vertices, so moving the reference itself can give the inverse result.
2. Save the asset and start a new session. In **Characters** rotate the model, toggle flight with **Space** and compare the ornament at rest and during its action. Press **H**. The contact sphere follows the size and hitbox settings. Extending a visible plate does not move that sphere.
3. If the pose is right but the shape needs work, inspect LOD 0. Preserve **Allow CPU Access**, normals, tangents and all three UV channels. UV0 carries material coordinates, UV1 U selects a joint and UV2 holds roughness and metallic response. Keep the three corners of a hero triangle on the same joint. Keep the character material in slot zero. The [runtime reader](UE5/Source/HouseRunner/Private/RunnerCharacters.cpp) needs the mesh buffers to build its movable procedural surface.
4. Check a fresh session again and compare one view from behind the hero. Record the rig name, changed joint and pose with your before and after views. Restore the original offset if the experiment is over. See [character editing](UE5/Characters.md#edit-a-character) for the material and sample fields.

### The apartment in Unreal Editor

[![Plant cart, sectional and wall prints seen from the coffee table](docs/ue5/living.png)](docs/ue5/living.png)

*Apartment in UE 5.9.0. These four views use inspection cameras at 1280 × 800 with reduced shadow and lighting settings. They show the saved level. See the [capture record](UE5/VERIFICATION.md#screenshot-provenance) for the viewport warning and the limits of the comparison.*

| [![Three separate pin-up prints above a cabinet](docs/ue5/corner.png)](docs/ue5/corner.png) | [![Garnet on the left cushion with stockings over the edge](docs/ue5/garnet.png)](docs/ue5/garnet.png) | [![Pearl arranged over the blue fold on the chaise](docs/ue5/pearl.png)](docs/ue5/pearl.png) |
|---|---|---|
| **Prints** · Compare the thin paper edge with the wall. | **Garnet** · Follow the seam over the front of the cushion. | **Pearl** · Check the edge of the translucent fabric against the fold. |

In **Apartment → Prints** count 25 prints at 24 locations. In the [layout](UE5/Source/HouseRunnerAuthor/Private/Lounge.inl), Cherry Sundae and Rosie share group 339. Look for each print's own mesh, material instance and texture under [Lounge](UE5/Content/HouseRunner/Lounge). The older atlas still serves other surfaces.

In **Apartment → Sectional → CouchSets** inspect a [garment](UE5/Content/HouseRunner/CouchSets) from the front and at a grazing angle. Separate the translucent nylon from the opaque trim. Keep the support tags when editing. The folds are authored into the mesh. When a support breaks, [the pawn](UE5/Source/HouseRunner/Private/RunnerPawn.cpp) hides dependent props until every missing support group returns. Check both partial loss and a full repair. See [materials and clothing](UE5/ArtDirection.md#pin-up-prints-and-clothing).

### Build a skeletal rig from the Blender objects

**FBX exercise.** Use a separate Unreal project for this experiment. Build a conventional skeletal mesh with one rigidly weighted bone per moving section. This lets you compare a bone animation with the same object motion in Blender. The v0.9.0 game uses the Static Mesh and Data Asset workflow above. Keep the Blender source and the game-ready banks as master copies. Begin with a small wildlife rig before attempting a 303-object hero. The steps below describe a proposed conversion. The Windows release checks cover no FBX round trip.

### 1 · Make a calibration asset

1. Choose the carpenter ant. Duplicate its collection in a separate Blender file. Retain the originals as animation drivers. Add an asymmetric marker on the animal's **left**, an arrow toward the nose and a length reference. Keep these in a temporary verification collection.
2. Decide whether the separate project uses real room scale or a larger miniature stage. In Unreal's usual centimetres the ant's nominal 15 mm becomes **1.5 cm per model unit**. At a deliberate 100× exhibition scale it becomes 150 cm. Use the same scale factor for offsets, collision and camera travel. A hero workshop millimetre becomes 0.1 cm at true scale. The scare stage uses a separate projected camera and has no physical body length. [Epic's units reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/units-of-measurement-in-unreal-engine) describes the editor units.
3. The target basis is X forward, Y right, Z up. For conceptual checks, a wildlife point maps to (x, −y, z), a hero point to (y, x, z) and a front-facing scare to (−y, x, z), before unit scaling. These are expected final component directions, so apply the axis conversion only once. Use the marker to catch a mirror or double rotation. If writing a custom converter, also handle winding and normals when changing handedness. See [Epic's coordinate guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/coordinate-system-and-spaces-in-unreal-engine).

### 2 · Convert an object rig to bones in Blender

1. At the reference pose, parent the target skeleton to a single stable root at the origin. Make a bone at each moving object's pivot with a nonzero length pointing toward its first useful child. Preserve parent relationships and bone roll. For a leg, use root → thorax → upper leg → lower leg. Keep separate joints for both mandibles. Leave a nonzero length even when the mesh is tiny.
2. Duplicate the visible geometry as the final skinned mesh. Clear the duplicate's original animated parenting while keeping its reference world pose. Preserve material assignments. For each rigid part, assign all its vertices to one vertex group matching its bone name at weight **1.0**. Add an Armature modifier using the new skeleton. Check for unweighted vertices and duplicate transforms before joining compatible meshes.
3. Drive pose bones from the original object animation, preserving bind offsets. A reliable script can evaluate each object's matrix relative to the collection root at bind and at sample time. In a common armature space, compute `bonePose(t) = object(t) × inverse(object(bind)) × boneRest`. This maps the rest bone through the source object's change. Evaluate parents before children. Key the resulting local transforms after accounting for parent and rest matrices. A bone copying absolute object rotation without the offset can twist on frame one.
4. Alternatively, align helpers to the desired bone frames and use temporary transform constraints. Bake the evaluated pose on every frame using visual keying, then disable the driving constraints and hide the source hierarchy. Compare the baked result against the original at the start, stride extreme, attack contact and closing key. If a joint doubles its displacement, check for a mesh still following both the original parent and the skin.
5. Separate the wildlife ranges into six actions with the original closing poses. For a loop of 16 samples, preserve the return to pose zero at the boundary. Check the playback length after import so the seam does not acquire a held extra frame. For a one-shot attack, use the desired windup and the contact phases above to set playback rate. Hero flight appendages that switch visibility need explicit variants, material masking or separate attached meshes. Their workshop visibility flags may not survive skeletal export.
6. Use material slots or bake pigment to a vertex color layer. If using the latter, split vertices where adjacent faces need different colors. Reserve a mask for luminous areas. Recreate the shader's response with a new material in the target project and compare it under daylight and a dim light. The source's viewport colors and custom `emission` property do not automatically reproduce the native shader.

### 3 · Export and import one action first

1. Select only the skinned geometry and armature. Use **File → Export → FBX**. Restrict output to selected mesh and armature objects. Disable added leaf bones. For the initial skeleton export, omit animation. For a test Attack export, enable baking, use a one-frame sampling step, set simplification to zero, and disable export of unrelated NLA strips and all other actions. Keep the same root, bind pose and conversion settings for every clip. The [Blender export operator reference](https://docs.blender.org/api/main/bpy.ops.export_scene.html) lists the settings.
2. Save one file per animation. Epic specifies FBX 2020.2 for its pipeline and warns of version mismatches. Blender's exporter may differ. Check a single mesh and attack before processing a batch. See [Skeletal Mesh import](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-skeletal-mesh-pipeline-in-unreal-engine) and [animation import](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-animation-pipeline-in-unreal-engine).
3. In the Unreal Content Browser, create a folder for the ant. Import the mesh as a **Skeletal Mesh** and create a new Skeleton. Inspect the root, left marker, measured size, surface normals and material slots in the Skeletal Mesh Editor. Import the Attack file with animation enabled and select **that same Skeleton**. Confirm the sequence's frame range, pose and expected playback length.
4. Remove the temporary calibration geometry after verifying the conversion. Add Rest, Patrol, Alert, Chase and Hurt using the same skeleton. Use an Animation Blueprint to select motion states. Drive travel from the actor and avoid applying displacement twice. Keep physical collision simple. A small capsule or sphere is closer to the gameplay model than individual colliders on every leg.
5. In the Animation Sequence, add a sound or effect Notify at the contact marker. Use the two shrew markers where applicable. Keep the authoritative damage decision in the gameplay simulation and route only presentation cues through the Notify to avoid double hits. [Epic's Animation Notifies reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-notifies-in-unreal-engine) describes the sound, particle and custom event tracks.
6. For a hero, keep a separate layer for the ultimate and another for the looping trait. Preserve the additive offsets and multiplicative scale behavior described above. For a scare, use a dedicated camera and render target with empty background, then composite over the room below the HUD. Trigger its stereo sample once, with a single clock for pose and effects. Disable collision and navigation on the performance actor.
7. Compare a neutral front view, left profile, top view and real gameplay distance. Check known dimensions, foot slip, shutter-like wings, attack timing, normal direction and left/right audio. Inspect a wide and narrow aspect ratio. An Unreal preview alone does not validate a HouseRunner export.

### 4 · Bring a design back to HouseRunner

Return approved edits to the matching Blender project. Unreal asset files do not load directly into the v0.2.0 SDL2 game. For a rigid wildlife or scare animation created on bones, sample each bone's change relative to bind, apply it to the matching child object, bake its object transforms and inspect the original local axes again. Preserve the appropriate root ID. For heroes translate the approved change into supported offsets, scale, pigment, ornament keys or native rig changes. Then follow the matching bank export above.

## Installation and review

**UE5 Rebuild** · Keep edited packages with the project and [cook a fresh copy](06-Build-TheGame-.md#cook-and-stage-the-apartment). Replacing a root bank alone cannot update a cooked mesh. To regenerate characters, first read the [source recovery procedure](UE5/BlendSources.md#repeat-the-audit-on-windows) and [regeneration rules](UE5/Characters.md#rebuilding-the-cast). The authoring pass needs `Verification/Blend/Objects.csv`, the recovered hero banks, the wildlife and scare banks and `MI_Character`. A missing package can regenerate its whole character. `-ForceCharacters` can overwrite the entire cast. Back up manual edits first.

**Installing and reviewing a bank in v0.2.0**

Work in a disposable game copy. Quit the running game first. Install only the files you have generated and tested. For an unchanged export, compare each scratch bank against the shipped one with `cmp` before making any edits. For a changed export, preserve the original and substitute its replacement. The example for wildlife is below.

```sh
cp assets/fauna/fauna.bin Build/work/art/original-fauna.bin
cp Build/work/art/fauna.bin assets/fauna/fauna.bin
./Build/Ubuntu/HouseRunner --guide 29 --clip 5
```

For heroes use `assets/insignia.bin` and preview `--roster --character 1`. For apparitions use `assets/horror/scares.bin` and `--scare-guide`, then select Raven. Changed WAVs go under `assets/fauna/wav` or `assets/horror/sounds` with the same numbering and names. Restart the game to reload. A native source change requires a rebuild. To undo the example, quit and copy `Build/work/art/original-fauna.bin` back over `assets/fauna/fauna.bin`.

A repeatable offscreen check for an installed horror bank on Linux uses the actual renderer and three points in each performance. It needs an SDL2 build with the offscreen driver and a working desktop OpenGL context.

```sh
g++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Isrc \
  tools/horror/proof.cpp src/horror_render.cpp src/render.cpp \
  -Wl,--gc-sections -l:libGL.so.1 -l:libSDL2-2.0.so.0 \
  -o Build/work/art/horror-proof
Build/work/art/horror-proof
```

## Verification

**Windows v0.9.0** · The [recorded checks](UE5/VERIFICATION.md) include [roster and combat](UE5/Source/HouseRunner/Private/Game/RunnerChecks.cpp). The simulation equips the heroes, exercises class effects and checks the pose data with rendering disabled. It cannot judge a silhouette, the portrait lighting or the sound at a listener's ears. The four editor views above contain no character turntables. Use the [portraits](#heroes), [wildlife plate](#wildlife) and [lunge plate](#apparitions) to compare all 103 designs.

**Blender and SDL2 v0.2.0** · The following checks ran against the supplied libraries while preparing the SDL release. They establish what the original files contain and whether the export paths reproduce the banks. They do not establish how a changed rig looks in the UE5 apartment.

| Check | Outcome |
|---|---|
| Open and export the three supplied Blender projects | All three byte comparisons matched the shipped banks. Python 3.11 with Blender's `bpy` 4.3.0 API warned that the projects used a newer file subversion. The checks opened each scene without saving over it and wrote each export to a fresh path. |
| Hero inventory and export | 33 scenes, 5,006 body and deployment objects, 763 ornaments, 526 trait correction tracks and 4,300 ultimate tracks. |
| Native hero checks | 7,953 ornament samples passed loop, orientation, size and visibility checks. A further 7,986 samples passed ultimate and trait combination checks on the floor and airborne. |
| Wildlife validator | 40 species, 240 distinct clips, 3,840 sampled poses, 990 rigid parts, 128,301 indexed vertices, 238,590 triangles. Tested sampled floor clearance and transform validity. |
| Apparition bank and offscreen renderer | 30 creatures, 345 parts, 168,428 indexed vertices, 320,194 triangles. The renderer produced 90 distinct frames. |
| Audio reproduction | All 160 wildlife and 30 scare WAVs matched byte for byte using Python 3.11, NumPy 1.26.4 and SciPy 1.17.1. The hero exporter also produced 396 individual previews. No listening panel or physical speaker test was part of these checks. |

**Before submitting a change** · Save the editable scene, its runtime bank, a before/after view and any related code in the same review. Include the character number, the tested action, one frame at contact and the game command used to reproduce it. Inspect a real-time loop as well as the sampled images. The checks above can accept a technically valid rig with a late wing, a crossed gaze or a covered reticle.

[Player guide](02-Game-Guide.md) · [Source code](01-Source-Code-Deep-Dive.md) · [Hero source notes](tools/heroes/README.md) · [Wildlife source notes](tools/fauna/README.md) · [Scare source notes](tools/horror/README.md)
