# HouseRunner hero workshop

Open **Players.blend** in Blender 4.3.2. Use the **Scene** menu at the top of Blender to select a character. Each scene contains one fully assembled playable rig, a portrait camera and three studio lights. Press Space to play all nine motion studies. The scene names start with the one-based character numbers used by the game. One Blender unit corresponds to one millimetre of the apartment.

Each part is an articulated mesh with its own transform curves. The seven base shapes follow the surface definitions in `shaders/beast.vert`, including the tapered spines and bent claws. Each scene groups its pieces into **Body**, **Deployed parts**, a named **trait ornament** collection and **Studio**. The same seven profile meshes are linked across rigs. Choose **Object → Relations → Make Single User → Object & Data** before experimenting with a single part in Edit Mode.

## Timeline

The 120-frame workshop runs at 12 fps. Timeline markers use the actual attacks and trait names of the selected character. Select a frame on the Timeline, select an object, then open the Graph Editor to change its movement. Press **Numpad 0** to look through the camera. The View menu also offers Cameras → Active Camera.

| Frames | Movement |
|---|---|
| 1–12 | Idle stance, breathing and other resting motions |
| 13–24 | Three strides of the gait cycle |
| 25–32 | Jump, rise, fall and touchdown |
| 33–44 | Primary charge and release |
| 45–52 | Secondary strike |
| 53–64 | Ultimate windup and release |
| 65–80 | Flight deployment and climb |
| 81–96 | Hover |
| 97–120 | Class trait, including personal ornament and body pulse |

## From Blender to the game

The game drives stance, aim, wall contact, flight, recoil and clearance procedurally at runtime. The Blender workshop reconstructs those poses from the same C++ rigs so that a designer can inspect and modify them in isolation. Its original ultimate and trait animations then return to the game through `assets/insignia.bin`. Blender is only needed for authoring.

The following edits export directly.

1. **Body dimensions and placement.** On a Body or Deployed mesh use **Object Properties → Transform → Delta Transform**. Change Delta Location in local millimetres or Delta Scale relative to the animated mesh. To apply the change throughout play, adjust the whole curve by the same amount at every key, including frame 1. Delta Scale must remain positive.
2. **Animated body details.** Use separate Delta Location and Delta Scale keys for the two actions. Frames 53–64 play once over exactly one second when firing the ultimate. Keep frame 53 neutral, gather energy at 56, release at 57 and follow through at 60. Return to the frame 1 values at 65. This gives the ultimate a smooth return to the live pose. Secondary attacks leave the ultimate layer inactive.
3. **Class trait motion.** Key Delta Location and Delta Scale between frames 97 and 120. A frame 121 closing key should match frame 97. The game applies the resulting corrections over any active movement. Select a glowing accent to inspect the supplied curves. To preserve the rest pose, keep the same neutral values on frames 1 and 96.
4. **Body pigment.** Edit **Object Properties → Viewport Display → Color**. The studio material reads that per-object color. An edited color replaces the game's live pigment on the corresponding part.
5. **Trait ornaments.** Inspect frames 97–120. Move, rotate or scale a piece and key its ordinary transform channels. Maintain quaternion rotation mode. Duplicate an existing ornament to create another piece with the same custom properties. Use unparented meshes without constraints. The game samples the action each frame, joins frame 120 to frame 97 and interpolates continuously. Set the custom property `hr_finish` between 0.04 and 7. Values above 1 emit light. The budget is 128 pieces per hero.
6. Save the edited file under a new name. Export to a scratch path and validate it before replacing the installed bank.

During overlap, the game adds both location offsets and multiplies both scale factors. Each offset is measured from frame 1. Each scale factor is relative to frame 1. The exporter references the seven renderer profiles. Freeform vertex sculpting, parent constraints and ordinary body pose keys remain Blender studies. To change the procedural silhouette or gait in the live renderer, update the corresponding C++ rig and recapture its poses. Keep the order of articulated pieces stable because body corrections use the pair of part index and surface profile. The runtime ignores a correction when its matching part is absent.

Run the following commands from the extracted game directory, changing the Blender path to the working copy.

```sh
mkdir -p Build/work/workshop
blender --background tools/heroes/Players.blend --python-exit-code 1 \
    --python tools/heroes/export.py -- Build/work/workshop/insignia.bin
g++ -std=c++17 -O2 -Isrc tools/heroes/validate.cpp src/insignia.cpp \
    -o Build/work/workshop/validate
Build/work/workshop/validate Build/work/workshop/insignia.bin
```

The validation checks all 33 sets, 241 samples per hero, moving ornament positions, loop seams, orientation and scale. The following optional test uses the actual game bodies. It checks that each ultimate has a distinct windup and release, returns to neutral at one second, and composes with an active trait on the ground and in flight.

```sh
g++ -std=c++17 -O2 -Isrc tools/heroes/actions.cpp src/insignia.cpp \
    src/beast.cpp src/mechs.cpp src/wilds.cpp src/arcane.cpp src/flight.cpp \
    src/forge.cpp src/visitors.cpp -o Build/work/workshop/actions
Build/work/workshop/actions Build/work/workshop/insignia.bin
```

Once the checks pass, preserve the old bank, install the new file and restart HouseRunner.

```sh
cp assets/insignia.bin Build/work/workshop/before-edit.bin
cp Build/work/workshop/insignia.bin assets/insignia.bin
```

## Rebuilding from the native rigs

The following commands create a fresh Blender scene and export. They keep existing designer edits safe in their original file. The source rig entry points are in `src/beast.cpp`. The individual bodies and their flight mechanisms live in `mechs.cpp`, `wilds.cpp`, `arcane.cpp`, `flight.cpp`, `forge.cpp` and `visitors.cpp`. New heroes need a roster entry, a matching C++ body implementation, and a class index supported by `tools/heroes/insignia.py` and a named ultimate movement in `tools/heroes/ultimate.py`.

```sh
mkdir -p Build/work/workshop
g++ -std=c++17 -O2 -Isrc tools/heroes/capture.cpp src/beast.cpp \
    src/mechs.cpp src/wilds.cpp src/arcane.cpp src/flight.cpp \
    src/forge.cpp src/visitors.cpp -o Build/work/workshop/capture
Build/work/workshop/capture Build/work/workshop/poses.bin
blender --background --factory-startup --python-exit-code 1 \
    --python tools/heroes/build.py -- Build/work/workshop/poses.bin \
    Build/work/workshop/Players.blend Build/work/workshop/insignia.bin
```

`workshop.py` builds the surface profiles, assigns materials and writes transform curves. `insignia.py` authors the eight families of orbiting ornaments and individual variations. `build.py` sets up the studio. `ultimate.py` writes each hero’s individual anticipation, release and recovery, along with the trait pulse on selected highlights. `export.py` writes the indexed binary consumed by `src/insignia.cpp`. The loader verifies the roster names before it accepts the bank.

Use the saved capture to compare a freshly generated workshop with the game. The comparison checks each surface profile and fifteen samples per hero. Compare the untouched workshop before applying any artist adjustments.

```sh
blender --background Build/work/workshop/Players.blend --python-exit-code 1 \
    --python tools/heroes/compare.py -- Build/work/workshop/poses.bin
```

## Rendering the roster

`gallery.py` poses the character meshes from the saved scenes and reads each name, class, trait and move from the scene properties. It builds a temporary studio board and renders it with Cycles. The command leaves the original Blender file unchanged. Append `--preview` after the output filename for a fast proof at 45% scale.

```sh
mkdir -p Build/work/workshop
blender --background tools/heroes/Players.blend --python-exit-code 1 \
    --python tools/heroes/gallery.py -- Build/work/workshop/HouseRunner-Roster.jpg
```
