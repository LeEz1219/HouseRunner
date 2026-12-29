# HouseRunner v0.2.0 development notes

> **Legacy v0.2.0 reference** — This page covers the SDL/OpenGL game. For the Windows v0.9.0 UE5 Rebuild, see the [overview](README.md), [build instructions](UE5/README.md), [player guide](UE5/PLAYER_GUIDE.md) and [verification](UE5/VERIFICATION.md).

The native Linux game builds with C++17, SDL2 and desktop OpenGL 3.3 core. The repository contains sources, room data, three Blender projects, the runtime banks, sound generators and tests. Survival combines movement reports, encounter recovery, route planning and traversal. Exploration keeps the shared skills and scares with free attacks and unlimited thrust.

After [setting up the Ubuntu test build](06-Build-TheGame-.md#checks-for-maintainers), run `sh Build/run.sh` to open the title or `sh Build/run.sh --setup --cycle 90,60,30` to inspect a short cycle. The [player guide](02-Game-Guide.md#choose-the-clock-before-the-difficulty) covers the pre-run controls. The [Director notes](docs/Director.md) explain the new search logic, measurements and replay tools. The [Survival notes](docs/Survival.md) cover damage, difficulty and schedule rules.

Run `ctest --test-dir Build/Ubuntu -R '^review$' --output-on-failure` in the full Ubuntu build to exercise the 22 [gameplay regression checks](tests/review_test.cpp). They cover player input, delayed attacks, records, retries, rooftop routes, pursuit, nests and the UI. The Linux graphics checks use SDL offscreen with OpenGL.

## Code map

| System | Files | Where to start |
|---|---|---|
| Startup | `src/main.cpp`, `src/gpu.cpp`, `src/settings.cpp` | Read and validate profiles, apply command-line overrides, initialize video, validate the GPU and recover once on mismatch. |
| Screens | `src/screen.hpp`, `src/screens.hpp`, `src/input.cpp`, `src/play.cpp`, `src/title.cpp`, `src/panel.cpp`, `src/selection.cpp`, `src/guide.cpp`, `src/map.cpp`, `src/console.cpp`, `src/results.cpp` | One object per page holds its state, input and drawing. `Game::handleInput` sends each event to the open screen and `Game::change` switches between them. |
| HUD and drawing | `src/ui.cpp`, `src/title_accent.hpp`, `src/vitals.cpp`, `src/instruments.hpp`, `src/skill_icons.hpp` | The title combines a cached apartment background and live rig. Weighted reservoir sampling chooses a readable material and preserves it until the displayed hero changes. |
| Simulation | `src/world.hpp`, `src/world.cpp`, `src/clock.hpp`, `src/session.hpp` | `World::step` advances one tick: phase boundaries, scares, cooldowns, dawn, movement, damage and defeat. It draws and plays nothing, and reports what happened as a `Signal`. |
| Presentation | `src/game.hpp`, `src/game.cpp`, `src/session.cpp` | `Game` adds pages, picture, sound and saved preferences to a `World`. `Game::on` answers each `Signal`, including the one that records a score. |
| Movement | `src/motion.cpp` | Double-tap timestamps, thrust, hover, support, wall grip, camera and collision. Keep the perimeter and floor protected. |
| Heroes | `src/roster.hpp`, `src/rig.hpp`, `src/beast.cpp`, `src/flight.cpp`, `src/mechs.cpp`, `src/wilds.cpp`, `src/arcane.cpp`, `src/forge.cpp`, `src/visitors.cpp` | Primary windup, model materials and attack or flight poses. Model space uses millimetres. The apartment uses metres. |
| Classes | `src/selection.cpp`, `src/traits.cpp`, `src/insignia.cpp`, `tools/heroes/` | Shared effects and timers, browser, animation playback, editable Blender scenes and exporter. |
| Damage | `src/damage.cpp`, `src/fauna.cpp` | Contact rays, delayed casts, damage budgets per target and volley, destructible assemblies, ultimates and stagger. |
| Wildlife | `src/pacing.hpp`, `src/fauna.hpp`, `src/fauna.cpp`, `src/fauna_render.cpp`, `shaders/fauna*` | Difficulty profiles, daily progression, species data, local decisions, search reports, patrols, senses, attack timing, articulated rendering and webs. |
| Director | `src/director.cpp`, `src/pacing.hpp`, `src/vitals.cpp` | Movement packets, response slots, evidence priority, pressure, reassignment, withdrawal and optional diagnostics. |
| Navigation | `src/navigation.cpp`, `src/navgrid.hpp`, `src/climb.cpp`, `tools/navigation/` | Rebuild the grid with `Build/Ubuntu/nav_bake` when room geometry changes. Use `ctest --test-dir Build/Ubuntu --output-on-failure -R 'nav|director|climb'` to compare the bake and run the route, movement, Director and report tests. |
| Balance lab | `src/lab.cpp`, `tests/player_bot.hpp`, `tools/survival_report.py` | Run seeded Survival sessions on a bare `World`, export per-run data and summarize time-limited trials. |
| Rendering | `src/render.cpp`, `src/showcase.cpp`, `shaders/` | Lighting weights, per-piece visibility, studio portraits, temporal history and phosphor. |
| Jump scares | `src/horror_render.cpp`, `shaders/horror*`, `src/guide.cpp` | Load the animated bank, draw the close-up and composite each effect. Guide auditions have their own playback cursor. |
| Audio | `src/audio.cpp`, `src/event_audio.hpp`, `src/soundtrack.cpp`, `src/hero_audio.hpp`, `src/score.hpp`, `src/FaunaAudio.hpp` | Dedicated stereo stingers, wildlife emitters, impacts, movement and hero audio. |

## Settings and the Survival clock

Version 6 of the profile format appends `daySeconds`, `afternoonSeconds` and `nightSeconds` to the version 5 fields. The loader accepts versions 1–5 and fills in the standard schedule while preserving valid bindings, settings and records. Profiles before version 5 map retired model index 7 to Cindercrest. Versions 5 and 6 keep Axle at index 7. The next settings save writes version 6. Validation runs before replacing the in-memory profile or writing a new file. The save path uses a temporary file and an atomic rename. A profile that exists but is rejected (any parse or validation failure, a read error, or a version above 6) is never applied. `Settings::load` still merges the `easyBest`, `mediumBest` and `hardBest` values from its complete lines into `records`, never lowering one, and sets `preserve`. The next successful `Settings::save` renames that file to `demo3.conf.bak` after the replacement is flushed and immediately before the final rename, then clears `preserve`. If the backup rename fails, the save fails and the original stays in place. A missing file leaves `preserve` clear and never touches an existing backup.

The game writes through `Settings::saveChanges`. It merges each difficulty’s best by maximum and applies local changes relative to the last successful load or save. Unedited preferences from a restored profile take effect on the next launch. Launch options such as `--mute` or `--size` apply to the current session. `Settings::sessionOnly` keeps them out of the profile unless the player changes the same setting in a menu. Keep the merge fields in sync with the versioned serializer when adding preferences. Pending writes survive page changes and retry every two seconds outside play, with one final attempt on exit.

A Survival run is eligible for a personal best only while `Session::ranked` holds. `Session::start` sets it from the standard clock. `World::qualify` clears it for good on any simulated step, attack, ultimate or trait with `rate != 1` or a body size or hitbox other than 100%. Input events act between steps, so a step check alone would miss them. Changes made and undone while the simulation is paused leave the run eligible. `World::checkReach` also clears it after `outsideTicks` in total on the roof where `Navigation::follows` finds no route for a flyer.

`CycleSettings` defines the standard schedule, bounds and increment in whole seconds. The three sliders and `--cycle` accept 30 through 1200 seconds per phase in steps of 30. The title’s Survival page and the F6 shortcut in the main Controls & audio menu share the same controls. `cycleUI` in `src/screens.hpp` supplies the track positions for drawing and pointer input. The controls edit `prefs.cycle` before play. `Session::start` copies that schedule into `run.clock`. Changing the phosphor during a run affects the camera only.

One second equals 120 gameplay steps. Menus suspend the simulation. The session derives `afternoonAt()`, `nightAt()` and `dayTicks()` from cumulative phase durations. Each phase starts on its exact boundary tick. The HUD countdown rounds remaining seconds up and scales its arc by the current phase length. The same clock drives lighting, ambient music, monster perception, dawn and the results screen.

During Day the renderer computes the bright contribution as `(2^(3*(1-u)) - 1) / 7`, where `u` is elapsed Day time divided by the selected Day duration and clamped to [0,1]. The remaining contribution comes from Theater. Afternoon holds Theater at full weight. Night turns off room lighting and selects the white or green night vision pass. Dawn returns to Bright. A phase change or phosphor switch resets temporal history.

The standard schedule is a preset of 300, 180 and 120 seconds. `CycleSettings::standard()` checks all three values individually. Only standard runs can update the best whole seconds stored for each difficulty. Custom runs still report completed days and time since dawn using their own schedule. A retry keeps the difficulty and schedule and draws a new seed.

## Skills, recovery and scares

In Survival, primary, secondary and ultimate cooldowns use 12, 120 and 2,400 steps. Fuel stores 9,600 units. Normal climb and hover spend 20 per step, sprint climb spends 35, and recharge adds 16 per step. Empty fuel prevents thrust until the tank is full. A kill refreshes cooldowns and fuel, including a kill from a delayed strike. Active trait effects keep their remaining time.

A press made slightly early is kept. `World::queuedAttacks` runs at the start of each step. A primary still held when its recovery ends starts charging on the same step as a perfectly timed press. A secondary pressed in the last 18 steps (150 ms) fires when its recovery ends. A primary released during recovery and an earlier secondary press are still ignored. Leaving play, traveling or changing hero clears both. A successful secondary or Veil cancels a buffered secondary. The balance bot never presses early.

Survival disables passive regeneration. `World::refreshOnKill` applies the difficulty profile’s kill recovery once per defeated opponent. `Fauna::dawn` applies dawn recovery, resets pursuit evidence and restores defeated members of the existing roster once their nests are out of view. Injured survivors retain their current HP as the maximum grows. `Fauna::heal` caps recovery at full health and records the amount actually restored, including healing from traits. The lab checks damage against starting HP, actual healing and final HP.

`Pacing::traitHP` tracks the **35 HP** daily allowance shared by Dread call and Second sun. Only actual trait healing consumes it. `Pacing::morning` restores the allowance at dawn. Kills still refresh every skill and fuel, while the healing allowance survives both kills and hero changes. The HUD displays its remaining value above either healing trait. Exploration bypasses this limit.

The scare generator uses its own seeded random stream. Each start draws one of 30 IDs with replacement and schedules the next interval uniformly in integer ticks. Its lower bound is 22 seconds. Its upper bound is the lesser of 92 seconds and 299 seconds minus the sum of the preceding three gaps. Since the three gaps total at most 276 seconds, at least 23 seconds always remain. Counting the initial delay, every four gaps span at most 299 seconds. This guarantees four starts in every rolling 300 seconds of active play. `ScareTrack::draw` spells out its integer mapping because the C++ standard leaves `uniform_int_distribution` to each library. The mapping matches libstdc++, so earlier Linux seeds keep their schedules and every platform now shares them. The bound couples successive intervals. No phase or difficulty multiplier affects the draws. The scare renderer and audio callback have no damage or collision path.

## Character classes and animation

The ordered `roster` is the stable model ID registry. Append new heroes and choose a named class. The browser computes the member rows from class membership, with a five-row selection window for larger classes. Reordering entries would also reorder saves, sound banks and art. The compiler checks class membership and the four-member minimum.

| Component | How to extend a class |
|---|---|
| Definition | Add the hero to `src/roster.hpp`. Use an existing ClassIndex value to inherit the ability, duration, cooldown and trait icon. The command-line number is the index plus one. |
| Model | Connect its rig through `Beast::update`. Set the portrait scale in `src/showcase.cpp`. Give it a stable order of body parts. The root basis uses right, forward, up. |
| Combat | Add the three attack patterns and effects in `src/damage.cpp`, descriptions in `src/attack_hints.hpp` and shapes in `src/skill_icons.hpp`. Keep per-cast target limits even for delayed effects. |
| Art | Follow the [hero workshop](tools/heroes/README.md) to capture the nine sections, key individual ornaments and gestures, and export the bank. Preserve custom artist changes before regenerating a workshop. |
| Sound | Add movement, action, trait and preview voices in `src/hero_audio.hpp`. Extend the score table and theme count in `src/score.hpp`. Check the [audition guide](tools/audio/README.md). |
| Verification | Update count-dependent test fixtures and help text. Run `ctest --test-dir Build/Ubuntu --output-on-failure`. The same branch of `World::useTrait` should handle all members of a class. |

In Survival, `traitCooldown` counts down from the moment the player activates the ability. `traitLeft` tracks the effect separately. Swapping characters clears active player effects and retains the cooldown. An existing Dread stun belongs to its target. Exploration sets the cooldown to zero. All effects use the fixed simulation step, so opening the character browser suspends the live timers. The browser has separate audio and animation state.

Phase walk skips interior contacts while retaining the exterior bounds. The movement solver saves a clear position before entering solid geometry. A phase that expires inside a solid restores a clear position and resets the camera history. Veil suppresses detection, clears previous pursuit evidence and ends on a successful attack input. Titan surge records enhanced power on each attack so a delayed impact retains the correct damage after the buff expires.

At runtime the procedural rig builds its pose first. The Blender bank then applies persistent body edits, a one-second ultimate action and the looping class animation. When both play, relative translations add and scales multiply. The same bank drives the hero preview. The shipped artist guide lists exportable properties and the role of C++ for freeform silhouette or gait changes.

## Sound, HUD and rendering

### Music and event cues

The game samples danger at 20 Hz without advancing the AI random stream. Only an unobstructed pursuer that sees the player, a committed attacker or a recovering attacker within 0.42 metres counts. At least two threats separated by more than about 105 degrees in the local walking plane trigger the surrounded arrangement. This also works while gripping walls. The score and HUD use the same level. Escalation is immediate on the next sample. A drop from surrounded waits 1.5 seconds and a drop from plain pursuit waits 2.75 seconds. A pause freezes those timers. The opening cue ends after eight seconds, on danger or on leaving play. The title arrangements alternate every 16 bars.

The callback runs at 48 kHz. It reads a packed music level and scene, plus an atomic event mask. A run transition has priority over coincident menu taps and warnings. Each event has a four-take shuffle bag, a sample-based debounce interval and its own synthesized layers. Release ramps suppress old sounds on entering menus. The event synthesizer and score have independent state. Changing the volume and navigating menus do not change monster behavior. Run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'soundtrack|event_audio'` for the gameplay routes, the real Medium encounter and the event mixer. Run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'hero_audio|score'` for the score and character banks.

### HUD

The 99 individual attack icons and eight shared trait icons live in `src/skill_icons.hpp`. The common 40-unit drawing grid supports filled shapes, strokes, mirrored paths and tapered sweeps. The HUD uses logical pixels and submits its geometry together with the existing UI. In `ui.frag`, horizontal texture coordinates from 6 to 8 select a shaded disc, 9 to 11 select a radial halo, and 12 to 13 sample the circular defeat portrait. The portrait is rendered once per defeat from the killer's Attack clip. The clock, fuel, cooldown rings and attack sweeps read the simulation timers. Only the decorative glow uses a free-running pulse. Run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'minimap'` for the HUD, icon uniqueness, low health, refill, night vision, hidden HUD and map checks.

### Load time, glass and the depth pre-pass

`run` in `main.cpp` loads the animal meshes and the navigation grid and draws one hidden strike portrait before the title appears. On the development container these took about 66, 25 and 17 ms. They previously ran at the first hunt or the first defeat.

Every blended piece of the apartment uses the glass material, so `Renderer::glass` compiles `surface.frag` with `HR_GLASS` and drops the other materials. Captures match the full shader to within one 8-bit color level.

`--prepass` is experimental and off by default. It draws opaque room depth first and then shades only the nearest surfaces. At four test views this cut shaded opaque pixels by 1.6 to 2.2 times. It draws the room geometry twice, and in software rendering it was slower or no faster. Compare on a physical GPU with `--benchmark 2000 --travel 5 --quality high`, with and without `--prepass`. Up to 0.8% of pixels differ where two surfaces share a depth. The option needs OpenGL 4.5 or ARB_clip_control, and the game says so and carries on without it otherwise.

A driver error during a live frame is logged once per kind and the game continues. Captures, benchmarks and tests still stop on the first error.

Menus follow the display with vsync on. `menuDelay` sleeps only for the time left in a 60 fps budget when vsync is off.

### Stable wall art

The print faces above the sofa sit 0.45 mm above their backing. With a 0.72 mm near plane and 13 m far plane, one 24-bit fixed-depth step near 3 m is roughly 0.75 mm. Both surfaces could land in the same depth bin. The world pass now uses a 32-bit floating-point depth texture, reversed projection, a zero clear and a greater-than test. A zero-to-one clip range is selected when the driver exposes OpenGL 4.5 or ARB_clip_control. On older drivers three fragment shaders reconstruct depth from reciprocal clip W. Temporal reprojection and postprocessing use the same depth convention. The studio and scare passes retain their conventional depth settings. The meshes, UVs, colliders and normal destruction path are unchanged.

The regression test renders the actual sofa prints with stationary and moving cameras. It checks both frame-to-frame color error and depth at the paper surface, then destroys and repairs the picture. Run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'prints'` from the game root. On Mesa, exercise both paths with the same executable.

```sh
MESA_GL_VERSION_OVERRIDE=3.3 MESA_EXTENSION_OVERRIDE=-GL_ARB_clip_control Build/Ubuntu/prints_test
MESA_GL_VERSION_OVERRIDE=4.5 Build/Ubuntu/prints_test
```

| Preset | Moving mean absolute RGB change with conventional depth | Moving mean absolute RGB change with reversed depth |
|---|---:|---:|
| Performance | 21.82 | 0.10 |
| Balanced | 22.17 | 2.14 |
| High | 21.43 | 1.89 |

These measurements compare successive images on a 0–255 channel scale during a 16-frame camera sweep at 640 × 360 under Mesa llvmpipe. The camera advances 1.35 mm between samples. Small residual changes are expected from perspective and temporal sampling. See the [frame strips](docs/Wall-prints.jpg) and [test output](docs/validation.txt).

## Gameplay systems

**Unlimited actions.** The shared controls stay active in both modes. Only Survival arms cooldowns and calls the fuel consumer. Exploration passes the requested thrust directly to the motion solver. The normal input gesture and full-shot charge requirement are unchanged. Changing runs clears all skill state. Survival preserves recovery timers across hero changes.

**Mouse and audio sliders.** The mouse multiplier uses hundredths of the old 0.00242 radians per input count. For normalized pointer position t, the saved value is round(10 × 40^t) in [10,400]. This leaves extra travel for low sensitivity. Each audio channel uses a linear level from 0 to 100. A silent jump scare leaves the score level unchanged. A pointer release, focus loss or menu change commits a drag. Keyboard and console edits apply immediately. `Game::saveSettings` marks the profile as changed and `settleSettings` writes it after half a second without another edit, and never during play. New records, GPU restarts, minimizing and exit write at once. In the settings grid the four negative row indices denote sensitivity, music, effects and jump scares in that order.

**Minimap.** Both HUD and full map share a floor-plan transform. A 216-unit width spans 8.5 world metres. The camera vector is projected onto XY with screen Y inverted. Markers near the player arrow are suppressed. The HUD only submits this map in Exploration. The map regression checks actual submitted UV coordinates over 150 frames.

**Environmental damage.** The damage system maintains 240 HP per compact assembly or large structure section. The whole-object threshold is 0.2772 m on the longest axis, with authored whole props taking precedence. Each pool records contributing cast IDs until destruction or repair. A fresh pool can receive at most 12 damaging casts before depletion. This also handles interleaved delayed attacks. Destroying all supports can collapse an attached object. A weakened contact receives an amber surface ripple. The HUD reports the last affected section for 1.2 seconds, prioritizing a break over a scratch. The console blast remains a direct repair and destruction testing tool.

**Sound design.** A dedicated hero synthesizer provides 33 sets of footfalls, landings, jumps, grip transitions, weapon attacks and flight sounds. The separate audition synthesizer has no gameplay effects. The score fades through silence for key or tempo changes and keeps the beat across the two danger cues. During a full-volume jump scare the music falls to 17% of its current gain, during a guide or character audition to 29%, and during selected event cues to 57%. See [audio](tools/audio/README.md) and [composition](tools/audio/score_notes.md).

## Survival reproducibility

Open [the paired comparison](docs/Director-study.html) locally. Rebuild it without editing the saved runs using `python3 -B tools/encounter_study.py --current docs/encounters --html Build/Ubuntu/study.html`. To rerun the two Medium cases after compiling, use `./tools/director_trace.sh`. It also accepts zero-based indices in the range 0–98. For a fresh 297-run study use `python3 -B tools/encounter_study.py --current Build/Ubuntu/repeat --simulate 99 --jobs 4 --html Build/Ubuntu/repeat.html`.

### Additional diagnostics

Run `JOBS=4 ./tools/survival_trials.sh Build/Ubuntu/trials` after compiling. The [study notes](docs/Survival.md) explain the cohorts and trial caps. The historical comparison uses the frozen bot and a [small harness](tools/control/control.cpp) for the control cohort. All new trial rows come from `--balance` in the shipped game.

In a contact replay a low slanted prop could push a hovering player through the floor. Motion now checks each resolved position against the two permanent floor slabs. When a substep would end below the slab, motion rejects it and restores ground contact for an ordinary landing. The regression exercises the original wedge and a second low lip, testing hover release, retreat and Ghost phasing.

## How MazeRunner maps to the apartment

The reference is [LeEz1219/MazeRunner, main](https://github.com/LeEz1219/MazeRunner/tree/main/src/ai). The apartment adapts its evidence and pacing rules to continuous 3D movement. Its destructible surfaces are queried directly through the room collision hierarchy.

| Reference | HouseRunner implementation |
|---|---|
| [Perception](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/Perception.cpp) and [MonsterAI](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/MonsterAI.cpp) | Direct sight refreshes the target and velocity. A sound gives a noisy investigation point. Ground scent fades and is checked for occlusion. A lost contact leads to search and then return. |
| [DirectorRadio](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/DirectorRadio.cpp) | Displacement alone can send an out-of-range scout to a quantized sector. Local evidence wins. A report alone cannot authorize an attack. |
| [PackCoordinator](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/PackCoordinator.cpp) and [PackLearning](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/PackLearning.cpp) | Responders split between a clue, an intercept based on recent direction and an offset flank. Repeated movement strengthens the heading prediction. |
| [EncounterPacing](https://github.com/LeEz1219/MazeRunner/blob/main/src/ai/EncounterPacing.cpp) | Difficulty, day number and phase govern search frequency and group size. At 76 menace the Director recalls support. Reopening requires both a minimum hold and menace at or below 26. |

The 40 records in `wildlife` use stable zero-based indices for meshes, sound filenames and AI branches. The guide is one-based. Each record includes measurements, sensory ranges, speed, windup, recovery, memory, home, attack, tactic and counterplay. Preserve this ordering when replacing artwork. Each seeded roster includes all nine territories and at least one airborne animal per five monsters.

| Phase endpoint | Sight range multiplier | Hearing range multiplier |
|---|---:|---:|
| Bright | 1.36 | 0.64 |
| Theater | 1.00 | 1.00 |
| Night, either phosphor | 0.68 | 1.55 |

Both ranges interpolate linearly over the chosen Day duration. These lighting factors multiply the species ranges and difficulty modifiers. Facing, target motion, weapon noise and cover further affect detection. Nearby AI runs at the fixed step. Distant patrols accumulate roughly 100 ms between updates. Perception samples every 40, 87 or 230 ms according to range.

`Fauna::morning` scales the opening respite to fit the chosen Day. `Fauna::pressureWave` tracks the time since a nearby threat or committed attack. A successful dodge still counts as contact. Scheduled searches can refill vacant roster slots at distant nests outside the camera’s view. Each live species retains its position and no species gets a second slot. The [Survival notes](docs/Survival.md) describe how the balance lab measures these encounters.

In Survival, investigating animals plan routes through the live grid. Ground hunters follow the route using local steering, support and clearance probes. Flying hunters can visit feeding sites along three clear segments, testing current room geometry. If a tabletop has collapsed, the route can descend to the next intact surface. These routes run independently of the player. Species vary in ambush, orbit, pounce, charge, attack timing, poison, silk and healing behavior. A committed attack checks range and the intact surface mask again at contact. The shrew can attack twice. Damage cannot erase the attack cooldown.

The wildlife hit volume uses three overlapping spheres along the spine. An attack can improve an earlier graze up to its full per-target budget. Appendages remain cosmetic. Local steering can fail around narrow gaps or complex overhangs. Climbers require a continuous grip and a supported landing. Web strands have no individual collision constraints. The renderer uses art-directed contact shadows and can show occasional overlap near sharp corners.

## Art and sound

The [wildlife workflow](tools/fauna/README.md) covers 990 articulated mesh parts, 240 clips and 3,840 sampled poses. Runtime dual quaternions interpolate the parts on the GPU. The [jump scare workflow](tools/horror/README.md) covers 30 close-up rigs with 41 frames apiece, ID-specific shaders and an independent visual test. Humanoid apparitions share base anatomy and end at the torso. Re-exporting each Blender project in Blender 4.3.2 produced a byte-for-byte match with its runtime bank.

The [audio workflow](tools/audio/README.md) describes the 160 mono wildlife cues and 30 stereo stingers. All are synthesized PCM16 at 48 kHz. The positional mixer supports up to 32 overlapping wildlife voices. Sound propagation approximates distance and direction. Each scare has a dedicated stereo voice lasting 69,600 frames. Rebuilding the sounds requires Python 3, NumPy and SciPy.

## Reproducing the checks

From the extracted game folder, install CMake, build-essential, the SDL2 and GL runtime libraries, Python 3 and NumPy. SDL needs offscreen support. On a headless Mesa system the following commands run the main checks.

```sh
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON
cmake --build Build/Ubuntu --parallel 4
SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 ctest --test-dir Build/Ubuntu --output-on-failure -j2
readelf -d Build/Ubuntu/HouseRunner | grep NEEDED
```

The full CTest suite includes settings migration, phase boundary tests, standard and custom record handling and a startup test that drags all seven sliders at 800 × 600 and verifies their values after restart. `ctest --test-dir Build/Ubuntu --output-on-failure -R 'pacing|deterministic|survival_stats'` isolates the encounter and reporting checks and compares CSV output from single-worker and multi-worker trials. For longer runs see [Survival testing](docs/Survival.md).

The [validation summary](docs/validation.txt) lists release checks. The graphics tests ran on Mesa llvmpipe at OpenGL 3.3. Driver selection and restart recovery use simulated adapters in a separate test binary. Physical NVIDIA performance, desktop behavior and speaker output remain unverified.
