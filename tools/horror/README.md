# Jump scare creatures

[The reference plate](JumpScares.jpg) shows the 30 animated apparitions at the first lunge, drawn by the in-game OpenGL shaders. The first ten are specters, the next ten are undead and the final ten are supernatural beasts. These are 3D cinematic close-ups. Humanoid rigs end below the shoulders or chest. Their hands, jaws, masks, wings and other moving parts are articulated in Blender. They have no navigation, collision, hit response or damage code.

## Preview one performance

Use the in-game console command `scare 10` to summon Whisper Choir, or run `sh Build/run.sh --play --scare 10` from the game root. Substitute 1 through 30, following the numbers in the plate. The console and launch arguments are one-based. Blender collection numbers, the root property `scare_id`, shaders and filenames are zero-based. Whisper Choir is collection 09 and plays `assets/horror/sounds/09.wav`.

## Edit in Blender

Open [JumpScares.blend](JumpScares.blend) in Blender 4.3.2 or compatible. Select a collection in the Outliner, expand its root and select the moving mesh to edit. Press Numpad Period to frame it and use the timeline to inspect frames 1 through 41. The models face the front view along negative Y, with Z up. The grid spaces characters apart in the authoring scene. Moving the empty at the top of a collection moves its display position only. Change the child called **camera lunge** to edit the whole trajectory.

The root empty carries `scare_id` and `hue`. Keep one root per index in 0 through 29. The hue is the RGB light color with channels in [0, 1]. Each mesh under a root becomes a rigid animated part. Parent new pieces to the hinge or body part they follow. Move their local origins to the intended pivot before keyframing. The exporter supports up to 128 mesh parts, 200,000 indexed vertices and 400,000 triangles for one apparition. Use nonzero scale. Avoid moving through zero scale or flipping a joint by more than 90 degrees between consecutive frames.

Use the material's viewport diffuse color for the base pigment. Add the numeric material custom property `emission` between 0 and 1 to control glowing eyes, flames and similar highlights. Use separate meshes and object transforms for animated deformations. Geometry, modifiers and material assignments are evaluated at frame 1. The exporter samples the resulting object transforms for each frame. Shape-key animations, animated mesh modifiers and custom node graphs require a different exporter.

The whole clip maps to one 1.45-second encounter. The first lunge peaks near frame 13, the second near frame 27. Fade-in, color separation and the final dissolve run in `shaders/horror_fx.frag`. The same file provides a distinct motif per ID, such as radial silk, a rippling diving mask or a rotating eclipse. `shaders/horror.frag` handles pitted surfaces, stains, highlights and emission. Room rendering finishes before the creature is composited. The gameplay HUD stays on top.

## Export changes

Save a backup of the edited Blender project. Run these commands from the game root.

```sh
blender -b tools/horror/JumpScares.blend --python-exit-code 1 \
  --python tools/horror/export.py -- assets/horror/scares.bin
sh Build/run.sh --play --scare 10
```

The renderer reads the exported bank on startup. Restart it to pick up changes. No C++ rebuild is needed for mesh or shader edits. A missing or incompatible bank triggers an error instead of silently dropping assets.

The procedural construction source is included for future variants. Running the following command **replaces both JumpScares.blend and scares.bin** with the script's designs. It discards manual edits to these two outputs.

```sh
blender -b -t 4 --python-exit-code 1 --python tools/horror/build.py
```

## Reproduce the visual check

The command below builds a standalone offscreen renderer that checks the same model and shader paths as the game. It verifies 90 nonempty, distinct images at normalized times 0.12, 0.31 and 0.65 across all 30 creatures. It also saves one PPM per creature if given an output directory. SDL2 must support the offscreen driver. The optional final line uses Python and Pillow to arrange the frames as a reference plate.

```sh
mkdir -p Build/work
g++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Isrc \
  tools/horror/proof.cpp src/horror_render.cpp src/render.cpp \
  -Wl,--gc-sections -l:libGL.so.1 -l:libSDL2-2.0.so.0 -o Build/work/horror-proof
Build/work/horror-proof Build/work/scares
python3 tools/horror/plate.py Build/work/scares Build/work/JumpScares.jpg
```

The released Blender source was reopened and re-exported in Blender 4.3.2. That export matched the included runtime bank byte for byte. The 90-frame check ran with Mesa llvmpipe. The integrated game was also checked using `--play --scare 10 --capture` with a PPM output path.
