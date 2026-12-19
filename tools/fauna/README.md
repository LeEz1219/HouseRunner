# HouseRunner animal studio

Open `tools/fauna/Fauna.blend` in Blender 4.3.2. Each of the 40 collections contains one animal. Mesh objects double as rigid joints, so a leg, paw, antenna or tail section can be altered with Blender's ordinary mesh and animation tools. The apartment reads the exported `assets/fauna/fauna.bin`. Playing the game requires no Blender installation.

## Making an edit

1. Save a working copy. In the Outliner, expand a numbered collection and select a part such as `08 Head`. Use **View → Frame Selected**. Use the overlapping circles in the viewport header to toggle overlays.
2. In Edit Mode, reshape the mesh around its object origin. The origin is the articulation pivot. To adjust pigment, use the material’s **Viewport Display → Color**. A material can be shared across several objects. Duplicate it before changing a single part in isolation.
3. For new details, parent the mesh to the moving part with **Keep Transform**. Apply object scale first. Keep the collection’s top Empty and its integer `fauna_species` property. The exporter follows descendants of that Empty, including children parented through other Empties.
4. Select a time range below in the Dope Sheet. Modify rotation and location keys, then preview the seam. The ground-clearance track is editable on the invertebrates and on the field mouse and dwarf hamster. The six vertebrates use keyed limb rotations from a two-link solver. Recheck floor contact after changing limbs.
5. Save the edited scene, export it and run validation. Restart the game to see the result. The field guide provides a close view of each clip.

| Animation | Exported frames | Closing key | Action |
|---|---|---|---|
| Rest | 1–16 | 17 | Breath, feelers, ears and small posture changes |
| Patrol | 18–33 | 34 | Walking, hopping or flight |
| Alert | 35–50 | 51 | Turn toward a stimulus and raise the body |
| Chase | 52–67 | 68 | Faster gait, larger strides or wing strokes |
| Attack | 69–84 | 85 | Windup, strike and follow-through |
| Hurt | 86–101 | 102 | Recoil and settle |

Markers identify each range. The last key on each row provides a closing pose in Blender. The game samples 16 poses per clip. It controls playback speed and the transition to recovery. Most attacks make contact near phase 0.56. The shrew closes its jaw twice, near phases 0.43 and 0.85.

## Export a saved scene

Run these commands from the extracted game directory. Substitute the path of the edited scene where appropriate. The second command runs the validator using Blender's bundled NumPy.

```bash
blender --background tools/fauna/Fauna.blend --python-exit-code 1 \
  --python tools/fauna/export_fauna.py -- /tmp/fauna-check.bin
blender --background --factory-startup --python-exit-code 1 \
  --python tools/fauna/validate_fauna.py -- /tmp/fauna-check.bin
```

After validation, copy the approved file into the game. Preserve a backup of any earlier custom export.

```bash
cp /tmp/fauna-check.bin assets/fauna/fauna.bin
```

To render a reference plate using the game fonts, run the following command. The plate spreads the flying insects’ wings and frames each species independently. Those presentation changes remain in memory.

```bash
blender --background tools/fauna/Fauna.blend --python-exit-code 1 \
  --python tools/fauna/gallery.py -- /tmp/HouseRunner-Fauna.png fonts
```

## Rebuild the authored meshes

`build.py` creates a new scene. It regenerates the authored forms and their keys from `invertebrates.py`, `vertebrates.py` and `neighbours.py`. Edits made directly in a saved scene are independent of this generator. Use a new destination to preserve those edits.

```bash
blender --background --factory-startup --python-exit-code 1 \
  --python tools/fauna/build.py -- /tmp/HouseRunner-fauna-rebuild
```

A rebuilt scene contains articulated shell plates and limbs, distinct eye and pigment patterns, head tracking, moving jaws, and keyed contact corrections. The cricket and jumping spider use aerial phases. The centipede has 15 leg pairs and a traveling wave. Winged species have separate hinges. The mouse, rat and shrew have articulated ears and tails. The gecko has spread toes and a banded tail.

### New rigs in demo3.4

The second collection occupies IDs 20 through 39. The green mantis keys its coxa and raptorial femur independently on both sides. The scorpion's tail has six moving links. Its pedipalps close separately during the strike. The millipede uses 23 moving body sections with paired leg fans and a curling defense. The slug and snail use waves through 14 segments and independent sensory stalks. The snail's spiral shell stays attached to the mantle. The ladybird opens its elytra over separate flight wings. The field mouse uses a 14-link tail, while the dwarf hamster has a short tuft and layered cheek pouches.

For a close look at contact timing, scrub around frame 78 in the Attack range. The game scales animation speed to attack windup. Clip names and part indices are separate from the creature sounds. The game reads those from the WAV bank.

## Runtime contract

The 40 species use integer IDs 0 through 39 in collection order. Studio placement of the collection root cancels on export. The nose points along positive X, positive Y is animal left and positive Z points up. Ground is Z = 0. One model unit is roughly one body length, excluding long antennae and tails. World size comes from the gameplay data.

The exporter evaluates static geometry at frame 1 and samples rigid transforms at the frames in the table. Apply any static geometry changes before export. Shape-key deformation, animated topology, texture maps, animated material nodes and weighted armature deformation are outside this format. Use separate rigid mesh children for animated features. Each animal supports up to 128 exported mesh parts. Nonuniform scale, reflections and shear must be resolved before export.

The little-endian header contains the eight ASCII bytes `HRFAUNA1`, then three 32-bit unsigned counts for species, clips and sampled frames. For each species there are three more 32-bit counts for vertices, indices and mesh parts. The following blocks appear consecutively.

| Block | Layout |
|---|---|
| Vertices | 40 bytes each. Nine float32 values for position, unit normal and sRGB color, followed by a uint32 part index |
| Triangles | Counterclockwise triples of uint32 indices |
| Poses | Clip, frame and part order. Each pose stores three rows of four float32 values with translation in the last column |

The game interpolates adjacent transforms. The supplied validator checks indexing, finite values, normal lengths, rigid transforms, motion uniqueness, and vertex clearance across all sampled poses. The renderer uses normalized dual-quaternion interpolation. Inspect fast rotations between the samples in the field guide, since a curved path can briefly dip below its endpoints.
