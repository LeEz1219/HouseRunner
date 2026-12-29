# HouseRunnerV0.2.0 · Source code deep dive

> **Legacy v0.2.0 reference** — This page covers the SDL/OpenGL game. For the Windows v0.9.0 UE5 Rebuild, see the [overview](README.md), [build instructions](UE5/README.md), [player guide](UE5/PLAYER_GUIDE.md) and [verification](UE5/VERIFICATION.md).

A delayed drill shot can remove a shelf after the player has changed characters. The room must lose the shelf, the camera must be able to pass through the gap, the creature standing on it must drop, and the next route request must consider the missing surface. The new hero must get credit if the delayed hit kills a hunter. This is a useful integration test for the entire engine. Follow that shot through the chapters below.

This guide covers the C++17 game, its OpenGL shaders and the tools that produce and test the runtime data. The [symbol reference](docs/reference/README.md) is part of this guide. It gives each named runtime type and function definition its own source link and explanation, including overloads, internal helpers and conditional platform implementations. Open the chapter for the system you are changing.

| When you are changing… | Find the exact implementation | Read the design first |
|---|---|---|
| Startup, settings, input, timers or headless trials | [Runtime](docs/reference/01-Runtime.md) | [Startup and ownership](#startup-and-ownership) |
| Collision, flight, weapons or destructible furniture | [Physics and combat](docs/reference/02-Physics-and-combat.md) | [How the apartment stays consistent](#how-the-apartment-stays-consistent) |
| Sensors, enemy states, the Director or routing | [Wildlife](docs/reference/03-Wildlife.md) | [From a clue to an attack](#from-a-clue-to-an-attack) |
| Character shapes, motion or Blender playback | [Heroes](docs/reference/04-Heroes.md) | [The playable rig](#the-playable-rig) |
| Cameras, materials, shadows, effects or frame timing | [Graphics](docs/reference/05-Graphics.md) and [GLSL](docs/reference/08-Shaders.md) | [What happens to a frame](#what-happens-to-a-frame) |
| Menus, HUD, map or icon drawing | [Interface](docs/reference/06-Interface.md) | [Input and interface](#input-and-interface) |
| Synthesis, wildlife playback, scares or adaptive music | [Audio](docs/reference/07-Audio.md) | [Crossing the audio thread boundary](#crossing-the-audio-thread-boundary) |

For a local build, start with the [build guide](06-Build-TheGame-.md). The examples here use paths relative to the source checkout and an Ubuntu executable named `./Build/Ubuntu/HouseRunner`. Run from the game root. If using a separate build output, point the command at its staged executable and keep the matching data beside it.

## Startup and ownership

Begin at [main.cpp](src/main.cpp). `main` selects an asset directory **before** dispatching any mode. It keeps the launch directory first, because a relative `--capture` filename belongs to the caller. The shell still opens a redirected CSV output in the shell’s current directory.

1. `--balance` in the first option slot calls `survivalLab` before display setup. This is the route for CPU experiments.
2. `Options` inherits `Settings`. The first parse discovers hidden or benchmark modes. A visible, ordinary launch may then load a saved profile and parse again so explicit flags take precedence. Hidden tests and benchmarks skip the saved profile. Parsing errors reach the startup exception handler.
3. `GpuChoice` applies the selected policy before SDL creates a GL context. A display failure can trigger **one** retry with `--safe-display` for a stale preference or failed automatic offload. Explicit non-auto choices and hidden runs fail directly. Once system graphics is selected the recovery branch cannot recurse.
4. `run` initializes the renderer, UI and player ornament bank, then constructs `Game`. This order matters because movement and damage immediately index the room. The scare mesh bank and sound samples load before the live callback starts. Missing sound clips can be silent while a missing required mesh or incompatible room aborts startup.
5. In play, the platform polls input, steps gameplay, publishes audio controls and renders. On normal return C++ destroys automatic objects in reverse declaration order. The `Platform` local is declared **after** the owning `unique_ptr<Game>` so it closes the SDL device before the callback’s userdata can disappear. Moving that declaration above the game pointer can introduce a shutdown race.

### The object graph

`Renderer` owns `Room`. `Game` is a `World`, the simulation, with a player in front of it, and references the renderer. That ownership may look unusual because collision lives in the rendering object. The renderer already has to decode the apartment’s packed vertex and triangle streams. Extracting full-detail positions during that read avoids a second independent room with a competing destruction mask. A `World` needs only a `Room`, so the headless lab fills one through [room_fixture.hpp](tests/room_fixture.hpp) and creates no renderer.

```text
run
├── Renderer ── owns Room { pos, idx, pieces, revision }
├── UI ──────── owns draw vertices and font resources
├── Game ────── references Renderer
│   ├── World ───── base class, references Room and reports signals
│   │   ├── Motion ──── reads Room, owns the lazy collision index
│   │   ├── Fauna ───── references Motion, owns actors and Navigation
│   │   ├── Damage ──── mutates Room, queries Motion and Fauna
│   │   └── Session ─── owns clock, cooldowns and scare schedule
│   ├── Beast × 2 ─ live player and independent browser preview
│   ├── Screen × 12 page state, input and drawing, borrowing Game per call
│   └── Audio ───── owns mixer, sample banks and control mailboxes
└── Platform ── owns device, window and context, borrows Game for audio
```

`World::World` in [world.hpp](src/world.hpp) fixes up the pointers between its members once they exist, and `Game::Game` adds the wildlife mixer. A test can exercise `Motion` alone, or instantiate a small `Damage` fixture with no enemy simulation. A live game expects the wiring to remain valid. Avoid moving a live state object to another address. A pointer to one of its members would still reference the previous storage.

### The simulation stands alone

[World](src/world.hpp) holds everything that decides an outcome: the player’s body and combat controls, the wildlife, the damage, the clock, class traits and record eligibility. `start` begins a run, `step` advances one tick, and controls such as `primary`, `jumpKey` and `useTrait` act between steps. It never draws, plays a sound, opens a page or reads a preference.

It tells the outside what happened through one virtual function, `on(const Signal&)`. [`Game::on`](src/session.cpp) turns each `Signal` into sounds, notices, light effects, a saved record or a page change. A signal arrives at the moment it happens. When `Attack` arrives, the charge is still in the pose, so the sound can use it. A bare `World` ignores signals, and [world_test.cpp](tests/world_test.cpp) checks that listening does not change a run.

CMake builds [world.cpp](src/world.cpp), [traits.cpp](src/traits.cpp), motion, climbing, damage, wildlife, Director and navigation as a separate `simulation` library. There the `HR_SIMULATION` definition turns an include of the renderer, audio, settings or SDL headers into a compile error. `world_test` links to that library alone, so a call into any other part fails to link.

To add a rule, change `World`. To show or play its effect, add a `Signal::Kind`, send it where the event happens and handle it in `Game::on`. The hero, body size and hitbox exist twice, in `World` for the rules and in `prefs` for the profile. Change them through `Game::equip`, which updates both.

### Where the platforms differ

| Contract | Ubuntu | Windows x64 | macOS on Apple silicon |
|---|---|---|---|
| Asset root | Parent of `/proc/self/exe` | Directory of the running module, using wide Windows paths | Canonical executable directory, or sibling `Resources` when launched from an app bundle with assets |
| Video | Desktop GL 3.3 core, optional offscreen SDL driver | Desktop GL 3.3 core, lazy function lookup in [win32_gl.cpp](src/win32_gl.cpp) | Forward-compatible GL 4.1 core, same shader sources |
| GPU policy | [gpu.cpp](src/gpu.cpp) checks inherited hints, Linux driver endpoints and actual vendor/renderer | OS policy, with exported high-performance hints | OS policy |
| Save root | Absolute `XDG_CONFIG_HOME` or `$HOME/.config` | Roaming `APPDATA` | Same XDG and home fallback as Ubuntu |
| Lab workers | POSIX child processes | Sequential trials | POSIX child processes |

[sdl.hpp](src/sdl.hpp) names the SDL2 types, scancodes, event types and flags used by this game, and [platform.hpp](src/platform.hpp) declares the functions, along with the GL subset. They are written by hand so that a build needs only the SDL2 runtime. The `Event` payload uses eight-byte alignment and 56 bytes of storage. The device descriptor is 32 bytes on the supported 64-bit targets. Those two sizes are asserted in every build. [platform_test.cpp](tests/platform_test.cpp) goes further and compares the values, field offsets and sizes with the real headers at compile time. It is skipped where the SDL2 development headers are missing, so install them (`libsdl2-dev` on Ubuntu) before changing `sdl.hpp`. It does not cover function prototypes or calling conventions. An SDL major-version upgrade still requires a fresh ABI review.

Windows GL calls go through the `HR_GL` macro. Each generated function caches its driver address on first use. `resolve` tries the system module and SDL and filters out invalid sentinel pointers. Keep this table, the declarations in `platform.hpp` and any extra imports in [render.cpp](src/render.cpp) synchronized. The byte count of `glBufferData` uses `std::ptrdiff_t` because a Windows `long` can be narrower than a pointer. The cache assumes the normal single-context process lifetime. A future in-process context switch would need to revisit that assumption.

### Persistent state is a small schema

[settings.cpp](src/settings.cpp) stores a versioned `.conf` file in the `houserunner` directory under the chosen configuration root. The filename and file header are part of the compatibility contract. Version 6 stores three additional phase lengths. `visit` traverses keys in a fixed order for both load and save. An old file stops at the fields its version knew. Later fields retain defaults. Early profiles require special handling for the old secondary binding, hover and retired slot 7. In particular, a pre-v5 profile selecting that slot migrates to model 0. Newer profiles keep Axle there.

Loading works on a temporary `Settings`. A malformed integer, unexpected suffix, duplicate binding, illegal boolean or invalid duration rejects the entire candidate. Saving validates first and writes a temporary file before replacing the destination. POSIX uses a uniquely created temporary file, a complete write loop and `fsync`. Windows uses wide paths, explicit flushing and replacement retries. A shared Windows temporary name means concurrent game processes should not be treated as independent editors of one profile.

`Settings::saveChanges` reads the profile again before a game write. It takes the better time per tier and replays edits since the last successful load or save over recovered values. A recovered hero or key layout stays on disk for the next launch. `Game::flushSettings` keeps failed saves pending, retries in menus at two-second intervals and makes a final attempt at clean exit. The defeat screen distinguishes an unsaved score from a confirmed record.

To extend the format, append the new field behind a version gate, update validation, bump the schema version and add old/new fixtures in [settings_test.cpp](tests/settings_test.cpp). Preserve the order of `Action` and the matching labels because the serialized key names come from that table. Store display order separately in `controlsOrder`.

## One frame and three clocks

The visual frame loop, simulation and audio callback have different clocks. A monitor refresh is a poor unit for a cooldown. A sample counter is a poor place to decide whether a player is surrounded. The code keeps each decision on the clock that owns the evidence.

| Clock | Driver | Examples of owned work |
|---|---|---|
| Frame | Monotonic elapsed time, with a capped delta for ordinary frame updates | Event polling, preview animation, camera input, score scene selection and rendering |
| Gameplay | 120 Hz accumulator while `page == Play` | Motion, damage, senses, health, weapon timers, phase transitions, records and scare scheduling |
| Audio | 48,000 stereo frames per second requested by SDL | Synthesis, envelopes, note timing, sample cursors, mix gain and delays |

The central loop is equivalent to this shortened excerpt.

```cpp
constexpr float step = 1.f / tickRate;
if (g.page == Play) {
    g.dtBank += dt * g.rate;
    while (g.page == Play && g.dtBank >= step) {
        g.tick(step, walk, strafe, sprint);
        g.dtBank -= step;
    }
}
```

The normal frame contribution is capped at 0.08333 seconds **before** multiplying by the console timescale. This prevents an arbitrarily long catch-up after a stall. The tradeoff is intentional loss of simulated time under severe stalls. Hidden and benchmark frames instead contribute 1/60 second each. At unit speed that is two gameplay steps per frame. A paused menu stops adding steps. Losing focus during play enters Pause, clears held gestures and prevents an abandoned charge firing when the user returns.

### Ordering inside a tick

[Game::tick](src/game.cpp) rechecks the current page and calls [World::step](src/world.cpp). Read the step in the following order when tracking a one-step discrepancy.

1. Fire any attack whose recovery has ended, then advance ticks, the ultimate pose, weapon recovery and the independent scare track. The `Step` signal ages the notice line. At a day boundary update the day number, prepare the morning and call `Fauna::dawn`. `survivalLight` sets the phase for pacing, and its `Light` signal carries it to rendering.
2. Advance charge and resolve thrust. Charge uses `ceil(wind × 120)` steps. Overclock adds two charge units per step. Depleted flight disables the current gesture. Apply movement penalties first and let `Motion::step` solve the requested displacement.
3. Save the kill count and impact serials, advance queued damage and credit delayed kills. An enemy defeated here cannot take a normal live turn later in the same tick.
4. Step the animals and then the player’s active trait. This order lets protection cover its last active tick. Overclock calls two extra weapon timer updates and can accelerate passive jet recharge when grounded or otherwise not flying.
5. Check rooftop reachability, critical health and defeat. `Game::tick` samples the danger music after a step that the player survives. A personal best requires the standard clock and a ranked run. `qualify` checks speed, size and hitbox on steps and at ability use, including input events between steps. `checkReach` checks the route twice a second above 2.15 m. A cumulative 1,200 stranded ticks end eligibility. A Survival defeat sets `over`, and the `Defeat` signal opens `GameOver`, which stops the gameplay accumulator.

**Boundary example.** With the standard 300/180/120-second schedule, ticks 35,999 and 36,000 lie on opposite sides of the Afternoon boundary. Night starts at 57,600. Tick 72,000 is Day 2, cycle offset zero. `remaining` uses ceiling division to avoid displaying zero throughout a phase’s last fractional second. The active session keeps a copy of the launch schedule. Changing pre-run sliders cannot shift an ongoing run’s dawn.

The [scare scheduler](src/session.hpp) has its own `std::mt19937` seeded from the run seed XOR `0xadd409b5`. Each appearance occupies 174 steps. The previous three gaps constrain the fourth so their sum is at most 299 seconds, including the initial wait. Since each gap is at most 92 seconds, the tightest fourth-gap maximum is 23 seconds, still above the 22-second minimum. The four-gap bound is a property of the scheduler. Opening a gallery or using a console scare is a separate playback operation. A scare has no path to `Damage::strike`.

## Input and interface

[input.cpp](src/input.cpp) separates continuous state from edges. Walking and strafing poll held keys. A jump, trait use or primary release is an event. Keyboard scancodes are stored directly and named in `Key`. Mouse buttons use `Mouse::Base`, 512, plus the SDL button ID. Fixed mouse aliases make left and right attacks available alongside key bindings. `Settings::assign` swaps an occupied binding, preventing two normal actions from owning one code.

A double tap can arrive entirely within a single rendered frame. `jumpKey` compares unsigned event timestamps with a 320 ms window and preserves a queued second impulse. Holding the second press for 0.14 seconds requests continuous thrust. That interval uses `dt / rate` inside a scaled simulation, approximating wall time even when the game runs slowly. On a system without relative mouse capture, middle-button motion aims and a short release can trigger the class trait. The fallback distinguishes a tap from a drag by accumulated displacement.

`Game::change` is the normal transition boundary. It ends active slider drags, calls `leave` on the old screen, clears inapplicable gestures, calls `enter` on the new one and updates capture. Console text entry and preview cleanup belong to the screens that need them. Assigning `page` alone bypasses those effects. The title’s character carousel can immediately equip a new model after a fit check. The dedicated browser edits a `candidate` and drives an independent `preview`. The two paths intentionally have different commitment points.

### One object per screen

Each value of `Page` has a [Screen](src/screen.hpp), declared in [screens.hpp](src/screens.hpp). `Game::handleInput` decodes an event and hands it to the open screen. `capture` has first refusal on every press and release: play keeps them all, the console keeps them for its input line, and Controls keeps one while it waits for a new binding. What `capture` declines becomes a `click` or a `key`. `scene` advances and renders what lies behind the interface, and `draw` paints the interface over it. No `draw` changes the game. Keep it that way, and put anything that advances with time in `scene`.

State used by one screen lives in that screen, such as the guide’s specimen or the age of the defeat card. State shared by several stays in `Game`: the menu cursor `row`, the browser `candidate` with its preview, the drag state and the notice line.

To add a page, append it to `Page` before `PageCount`, declare its screen, then add the member and its entry in `Game::screens` in the same order. [controls_test.cpp](tests/controls_test.cpp) checks that order. To add a control, define one `Box` or `Rows` beside the others in that screen’s file, paint from it and test clicks with `holds` or `at`.

### Logical layout and a shared draw stream

[UI::draw](src/ui.cpp) uses resolution-independent dimensions. Menu hit tests invert a centered scale based on the 1200 × 720 layout, with `min(width / 1200, height / 720)`. Input uses the SDL window dimensions while the renderer sees drawable pixels. `Game::pointer` does that conversion for every screen. The hit tests and the drawing of a menu read the same `Box` and `Rows` values. Test an ordinary display, a high-density display and a 4:3 window.

The interface builds vertices on the CPU. A `UI::Point` holds logical XY, UV and packed color. `quad` emits triangles, text uses atlas widths, and [ui.frag](shaders/ui.frag) chooses among font coverage, portrait, map, title, disc and halo paths using reserved UV bands. The [icon pen](src/skill_icons.hpp) draws on a 40-unit local grid. A polygon is ear-clipped with a 32-point limit and only its outside edges are feathered. Self-intersecting paths can stall triangulation. Split them into simple contours.

The map survey is 8.5 metres wide, centered at world XY (2.335, 0.61). Its Y sign flips because the HUD grows downward. The minimap suppresses markers close to the player arrow. Additional enemy meters use the inverse night-vision lens warp in [vitals.cpp](src/vitals.cpp) and visibility probes to avoid revealing covered targets. Changing [post.frag](shaders/post.frag) independently can displace these indicators.

The title accent is sampled from visible rig materials. [TitleAccent](src/title_accent.hpp) rejects low-contrast and neutral candidates and assigns triple weight near the roster’s signature color. With accumulated weight `W`, accepting a candidate of weight `w` with probability `w / W` leaves each earlier eligible candidate’s probability proportional to its own weight. Caching by model prevents flicker as the pose changes. This random stream never advances the enemy simulation.

## How the apartment stays consistent

Read [common.hpp](src/common.hpp), [motion.cpp](src/motion.cpp) and [damage.cpp](src/damage.cpp) together. Positions, camera clipping, enemy navigation and blast radii use metres. Rig builders use millimetres. A default player collider has radius **0.00345 m**. At that scale a tenth of a millimetre is almost 3% of a radius, so changing a small constant by eye can change what fits through a crack.

### A shared piece index

The apartment loader separates persistent geometry from changing state. `Room::pos` and `Room::idx` represent the full collision mesh. Each `Piece` has an index range, world bounds, an assembly ID, flags and `gone`. Flag bit 0 protects permanent geometry. Bit 1 forces a whole-object damage policy. Removing a piece changes the mask and increments `Room::revision`. Existing mesh indices stay valid after a fracture or a repair.

| Reader | How a break becomes visible | Why its cache remains usable |
|---|---|---|
| Player, camera, line of sight and projectiles | `Motion::Collision::query` skips a removed piece | The two-level spatial index stores immutable bounds and triangle IDs |
| World renderer | The submission loop skips `gone` pieces | GPU vertex and index streams retain their original offsets |
| Navigation | `Grid::sync` compares the revision, then checks piece state and updates affected cells | Each cell is recomputed from all remaining contributors, so one lost fragment cannot erase an overlapping wall |
| Climber | `advanceClimb` checks the revision and revalidates landing, passage and grip | A broken route is abandoned and normal falling can resume |
| Temporal history | `Renderer::render` compares `Damage::serial` with the previous frame | Discarding the old image avoids blending a vanished surface back in |

Changing arbitrary vertex positions would violate this model. A moving door, for instance, would need updated piece bounds, collision trees, candidate caches and grid contributions. Incrementing the revision alone covers a **mask change**.

### Fast local queries without replacing triangle tests

`Tree::split` builds a bounding volume hierarchy by partitioning on the longest extent at the median. Entries contain an axis-aligned box and a `next` index immediately after the subtree. A failed overlap test skips the entire subtree without recursion at query time. Top-level entries cover pieces. Per-piece triangle trees are created lazily when the first probe reaches a live piece. That trades a possible first-contact spike for lower startup work.

Short probes recur in the same small space. `nearby` hashes 6.25 cm tiles into 1,024 slots, stores the full integer coordinates to detect collisions and caches static candidates with an extra margin. Larger probes go directly to the top-level tree. The final query still checks the current mask and actual triangle. Avoid storing a cached hit without also accounting for a changed ray and a changed room.

`Motion::ray` normalizes direction and uses determinant and barycentric tests to find the closest triangle before the current limit. A miss still returns a position at the requested endpoint. Check `piece >= 0` before using the normal as an actual surface. For weapon rays, `Fauna::trace` also compares the closest intersections with three overlapping spheres along each live animal’s spine. A closer intact wall wins. Wings and feet can visibly extend past the gameplay volume.

### Movement, surface transitions and camera stability

`Motion::step` creates a desired tangent velocity. Diagonal input is normalized so it cannot multiply the speed limit. For a constant desired velocity the smoothing factor `1 − exp(−k Δt)` yields the same exponential decay over equal elapsed intervals. Collisions, jumps and switching acceleration rates make the full system nonlinear.

The integrator chooses `max(1, ceil(length(velocity) × dt / (0.38 × radius)))` substeps. For a default collider moving at 0.58 m/s over 1/120 s, the nominal travel is 4.83 mm. Each substep should cover at most 1.311 mm, so this example uses four. This bounds free translation. Contact corrections can be larger, which explains the extra checks for corner squeezes and the protected floor.

`advance` gathers nearby face and edge contacts, pushes the predicted center out along contact normals, scores candidate support and removes velocity components pointing into obstruction. A walking surface needs sufficient upward normal. Grip allows a transition to a steep surface by comparing the old normal and the approach direction. `carry` transports the tangent heading between normals. A nearly opposite pair needs a projection fallback to avoid a division by a vanishing `1 + dot(n, m)`.

**Two camera decisions prevent sickness and clipping.** The right and forward view basis comes from the independent horizontal heading, so gripping a wall does not roll the entire room. A ballistic jump holds the vertical camera pivot near takeoff height. Once that condition ends, a damped offset follows the player. `aim` checks the proposed boom with a center ray and four displaced rays, immediately reducing the allowed distance but easing the return to full extension. The visibility threshold has hysteresis so the body does not blink repeatedly at one distance.

Growing a collider keeps its foot point fixed. If two tangent spheres have radii `r < R` and their centers differ by `R − r` along a common up vector, any point inside the smaller sphere is at most `r + (R − r) = R` from the larger center. Testing the final sphere therefore covers continuous growth under that fixed-foot assumption. `Motion::resize` rejects nonfinite or out-of-policy values and keeps the original pose when the fit probe fails.

**Phase walk has a separate exit test.** During passage, interior contacts can be skipped while the permanent shell remains active. A sphere buried inside a thick closed mesh can miss every triangle at its surface. `canMaterialize` therefore also counts crossings on a non-axis-aligned ray through each containing piece. Odd parity rejects a candidate. The final `phaseExit` checks a swept sphere toward the original entry or known travel pads, including raised paths. A disconnected void can fit the sphere yet fail the exit check. The fallback is the original entry. Mesh parity assumes suitable closed surfaces and the limited path probes can reject a valid winding exit. Keep the fallback when editing this logic.

## A shot from input to rubble

Use Quarry, roster index 5 and command-line character 6. A primary press starts charging once the weapon is ready. The release calls `World::attack(false)`. The charge at release controls footprint continuously. Full primary damage changes discretely from 20 to 60 at full charge. A secondary uses 30 and an ultimate 120 before enemy-specific effects.

1. `World::attack` ends Veil when relevant, snapshots kill and impact counters, announces weapon noise and calls `Damage::attack` with the current camera and pose.
2. `Damage::attack` allocates one new `volley` ID for the trigger. Quarry schedules `4 + int(5 × charge)` contacts separated by 0.051 seconds. At full charge there are nine, scheduled from zero to 0.408 seconds, with radius 0.077 m. The first is immediate. Later ones are processed on the first simulation step whose accumulated delay is sufficient.
3. `Strike` copies the firing frame, tint, damage and ID. A nonzero `range` instructs `Damage::strike` to fire from the saved origin and direction against the **current** mask. A newly opened hole can reveal another target. Other patterns use stored impact positions. For those, the enemy direct-hit test rechecks whether the animal remains within the contact envelope.
4. `Fauna::blast` applies full power through the inner two thirds of the splash radius, tapering to 40% at the edge. An enemy with an earlier 24-point graze and a later 60-point hit from the same volley loses 36 more, for 60 total. The calculation subtracts the previous maximum. Each critter retains 16 recent volley records. If you substantially increase simultaneous attacks or their lifetimes, test for eviction while an earlier volley is still live.
5. `Damage::fracture` uses **first credit** for each structural pool and volley. A second impact from that click cannot reduce the same pool again. A fresh 240 HP section needs four separate full-power primary casts under direct damage alone. A single drill can still damage multiple exposed sections. Support loss is another route to collapse.
6. `World::impacts` reports changed counters, and `Game::on` answers with lighting and break cues. `refreshOnKill` runs after immediate casts and again around delayed simulation work. In Survival, it credits the difference in kill count, refreshes timers and fuel, and sets trait recovery to zero. This is how an earlier hero’s projectile can reward the current player.

A concrete regression fixture can put two independently supported thin plates more than 0.077 m apart along one ray, pre-damage the front plate to 60 HP, fire one fully charged drill and switch hero before the second contact. The first pulse should open the front plate. A later pulse should reach the second for at most 60 structural damage total. Repeat with repair before the delayed pulse and expect no residual attack. This is a suggested extension to the [combat](tests/combat_test.cpp) and [durability](tests/durability_test.cpp) fixtures.

### Why structures have their own bookkeeping

`indexRoom` groups fragments into assemblies. An authored whole prop or an assembly with maximum extent strictly below `0.21 × 1.32 = 0.2772 m` shares a pool. Larger assemblies normally expose per-piece pools. Only eligible lower assemblies can support an upper one. Each accepted support has a strictly lower base, so traversing ascending base height visits every possible supporting assembly first. There can be no support cycle under that ordering. The fracture pass can propagate arbitrary stack depth without a repeated global solve.

Generated secondary pulses trace from the cast origin when they land. The blast starts slightly back along that segment, and its sight probe checks ceiling clearance. Volta’s Chain bolt chooses each unvisited, visible assembly at the next 68 ms hop. A destroyed blocker can open a path between hops.

When all recorded supports are gone, a dependent assembly drops. A previously damaged larger group also sheds the rest when fewer than 28% of its original pieces remain after a loss. Those pieces leave the authoritative mesh. Visual debris uses bounded lists of up to 84 chip bodies, 216 sparks, 128 pending strikes and 144 effects. Chips have floor probes and bounce animation but never become new player obstacles. When adding an attack, count the simultaneous delayed contacts across sustained fire. Trimming the oldest queued entries changes gameplay if the pending cap is exceeded.

### Class effects cross subsystem boundaries

[traits.cpp](src/traits.cpp) separates `traitLeft`, `traitCooldown` and the activation-time duration shown by the HUD. Switching hero ends player-bound effects while leaving the cooldown. A target’s existing Dread timer belongs to that target. A kill can reset cooldown while an effect remains active. The healing allowance belongs to the day.

| Class | Implementation detail worth testing |
|---|---|
| Kaiju | Titan surge expands eligible attacks and snapshots enhanced wildlife power. `strike` multiplies flagged enemy power by 3/2 while passing base power to structural damage. |
| Cthulhu Creature | Dread call requires an unobstructed target within `0.32 × player size`. It sets target stun state and requests 10 HP per affected opponent. |
| Robot | Overclock advances windup twice as quickly. Two extra timer updates combine with the ordinary update for three recovery steps. |
| Fantasy Creature | Second sun requests 35 HP, clears empty-tank state and bypasses fuel spending during the effect. |
| War Marine | Bulwark sets the guard flag. Verify blocked-hit telemetry and expiration at an attack boundary. |
| Aliens | Veil clears recent evidence, noise and relevant pursuit state. The next successful attack path ends concealment. |
| Ghost | Phase walk couples damage protection to the movement and safe-exit logic. |
| House Pet | Zoomies clears slow effects, changes ground speed and increases jump impulse. Flight has its own speed branch. |

`Fauna::heal` charges only actual recovery against the 35 HP daily trait allowance. If health is 94 and Second sun is used at dawn before any other healing, the result is 100 and a 29 HP allowance. This keeps maximum-health activations from consuming an invisible cost. Weapon and fuel recovery use a separate rule. Normal thrust spends 20 of 9,600 integer units per tick, sprint ascent spends 35 and recharge returns 16 per tick. A fresh tank gives 480 normal spending ticks. Empty-to-full recovery takes 600 ordinary recharge ticks.

## From a clue to an attack

The [AI deep dive](04-GameAI-Deep-Dive.md) contains the mathematical and experimental treatment. The integration boundary for gameplay programmers is the distinction between an **order**, an **observation** and a **committed attack**.

- `Fauna::step` estimates player displacement and refreshes the navigation budget. During Veil, the director can relax without taking fresh movement samples. `direct` handles scent and movement reports, `assess` updates pressure and `broadcast` ranks responders using a shared coarse sector.
- `Fauna::think` selects actions using per-actor state. Nearby actors within 0.55 m receive frequent updates. More distant actors accumulate roughly 0.1 seconds before expensive decisions. Perception refresh uses separate nominal intervals of 40, 87 or 230 ms depending on distance. Actual execution is quantized by actor update times.
- `investigate` consumes an approximate goal and may ask `Navigation::plan` for a route. A single planning request can invoke several weighted searches if the kitchen portal split is attempted. A successful return can mean useful partial progress. It does not authorize combat.
- `sense` supplies local evidence. Entering Attack locks an aim point and potentially a small velocity lead. The active strike still checks contact and cover. The independent cooldown continues through a hurt reaction. A clear radio route does not imply a hit.

The 4 cm grid stores per-piece contributions. Searches inside the apartment use only the lower 55 layers of the 80-layer bake. Flyers can use 64 when either end is above the roof, crossing at a column that destruction has opened. Both work with 64-bit column masks for fast occupancy and support lookups. Aerial motion can advance four cells at a time in empty blocks. Ground logic compares surface heights and traversal capabilities. `beginClimb` then tests the actual mesh with floor, foot and shoulder probes. A coarse transition can fail even when both destination cells look legal.

Look first at `pace.stats.remoteOrders`, `routes`, `replans`, `reroutes`, `hunts` and `attacks` when diagnosing a quiet run. Orders with no route progress suggest a geometric issue. Routes with no hunts can reflect cover, distance or an evasive player. A transition from hunting to attacking with few hits can reflect successful dodges. Inspect a trace before changing damage. The `director` console command and `--director` overlay expose a subset of this state without changing sensor policy.

## The playable rig

The stable key is an index into [roster.hpp](src/roster.hpp). CLI and menu numbers add one. A `CharacterInfo` contains weapon names, windup, accent and class. A `HeroClass` owns a shared ability, duration and cooldown. `classRow`, `classMember` and `classSize` derive the browser groups without duplicating a second roster. Compile-time checks enforce class membership and the four-member minimum. Saves, portraits, attack switches, workshop data and audio tables all depend on index stability.

[Beast::update](src/beast.cpp) first builds a pose at the origin, where millimetre-scale details retain precision. The root is later placed relative to the collider center along the contact normal. `Rig3` converts local X/right, Y/forward and Z/up vectors into world-space directions scaled by 0.001. Each instance packs a center, three oriented half-axes, RGB and a coat scalar into 64 bytes. `8 × profile + finish` encodes the profile and surface response. [beast.vert](shaders/beast.vert) extracts the high component, deforms a shared sphere and corrects the normal for both deformation and nonuniform scaling.

| Builder | Zero-based IDs | Why the implementation is split |
|---|---|---|
| [beast.cpp](src/beast.cpp) | 0 | Cindercrest has a dedicated articulated tail bend and stomp transfer. |
| [mechs.cpp](src/mechs.cpp) | 1, 3, 5 | Mechanical components share hinge, recoil and emission helpers. |
| [wilds.cpp](src/wilds.cpp) | 2, 4 | Support gait and an independently oriented head drive the mantis and drake. |
| [arcane.cpp](src/arcane.cpp) | 6, 8, 9 | Bells, reef armor and moth wings use dedicated procedural builders. |
| [forge.cpp](src/forge.cpp) | 7, 10–20 | Jets, optics, joints, feathers and rotors are reused across specialized rigs. |
| [visitors.cpp](src/visitors.cpp) | 21–32 | Alien limbs, ghost cloth and pet variations share local attachment helpers. |
| [flight.cpp](src/flight.cpp) | 0, 1, 5, 6, 8 | Add-on propulsion uses the mount supplied by the base pose. Other builders handle their own flight appearance. |

The [Insignia](src/insignia.cpp) bank layers artist changes on top of this procedural result. `load` verifies the roster names, part counts, profile consistency, bounded transforms and the optional `KEY1` and `ULT1` sections before replacing the bank. `apply` uses a part index and a profile check. A changed profile can skip an edit. A reordered pair of parts with the same profile can silently target the wrong anatomy.

Persistent edits run first. The one-second ultimate has 12 samples and fades to a neutral displacement and unit scale. The repeating two-second trait has 24 samples and interpolates back to key zero. Relative translations add and scales multiply. Ornaments are appended after body adjustments. Interpolating their axes independently would introduce shear, so the implementation normalizes interpolated directions, reconstructs a perpendicular frame and blends the axis lengths separately. Apply this exactly once per fresh base pose. Repeatedly applying a scale to an already edited instance creates drift.

The live animation path reads real charge and motion. The browser drives a separate synthetic `Pose` through `posePreview`. If an edit is visible only in one view, compare the active action ages, the selected model, part order and the camera fit before modifying the mesh. The [art gallery](03-Character-Art-Gallery.md) covers the actual Blender files and exporter workflow.

## What happens to a frame

### Asset contracts

Most binary readers expect little-endian 64-bit desktop builds with the layouts checked in code. Treat these files as versioned game assets. A checksum or bounds check detects some preparation mistakes. These parsers have not been established as a sandbox for arbitrary downloaded mods.

| Input | Loader | Contract to preserve |
|---|---|---|
| `assets/room.d3`, unpacked from [room.zip](assets/room.zip) in a source checkout | [Renderer::init](src/render.cpp) | `D3HR` magic, 4,838 pieces, 3,265,813 vertices, 36-byte per-piece metadata, 28-byte vertices, global 32-bit indices, and two material ranges for each of three LODs |
| `assets/apartment.nav` | [navgrid::load](src/navgrid.hpp) | 48-byte header, sorted 12-byte records, room tag and record checksum |
| `assets/*.rgba` and `widths.bin` | [image](src/render.cpp) and [UI::init](src/ui.cpp) | Two 32-bit dimensions and RGBA8 texels, plus a separate three-face table of 96 advances each |
| `assets/insignia.bin` | [Insignia::load](src/insignia.cpp) | Hero names in roster order, body edits and sampled ornament and gesture data |
| `assets/fauna/fauna.bin` | [Renderer::initFauna](src/fauna_render.cpp) | Indexed rigid parts, six clips, 16 samples per clip and a valid joint index on every vertex |
| `assets/horror/scares.bin` | [HorrorRender::init](src/horror_render.cpp) | `HRSCARE1`, 30 creatures, 41 samples, 20-byte vertices and per-part affine rows |
| Wildlife WAVs and scare stingers | [FaunaAudio](src/FaunaAudio.hpp) and [Audio](src/audio.cpp) | Stable species or scare IDs, mono positional clips and separate stereo scare files |

The [offline apartment preparation script](tools/prepare.py) consumes original HRM3 data, original texture inputs and lighting output. The [lighting baker](tools/bake.cpp) and this script describe the conversion path. Those original upstream inputs are separate from the supplied playable apartment. Building the game uses the supplied runtime bank. Regenerating the room from scratch requires those authoring inputs. When replacing a room, update version and size assumptions in both room readers, travel pads, floor checks, level-specific lights and the portal, then bake and validate navigation again. The room tag covers shared piece bounds and metadata. A mesh change preserving that metadata can evade the tag, so compare a fresh bake as well.

### Rendering sequence

1. `Game::paint` chooses a title, guide, character portrait or world path. The world path creates small `FaunaDraw` records and visual strike and web lists. A dodged tongue uses the locked aim point so its miss remains legible.
2. `Renderer::render` selects an internal size and a fitted output rectangle. The apartment has three visual levels. A cheaper range may reuse the highest-detail indices. The CPU culls removed, off-frustum and subpixel objects, sorts opaque draws front-to-back and blended ones back-to-front, then submits each batch with `glMultiDrawElements`.
3. The hero and debris use instanced base geometry. Wildlife meshes use a buffer of dual quaternions. One joint pose costs two RGBA32F texels. With at most 128 joints, six clips and sixteen samples the upper bound is `128 × 6 × 16 × 2 = 24,576` texels per animal. Preloading this bank removes the need to rebuild every joint matrix on the CPU for every frame.
4. A 32-bit floating-point depth buffer is cleared to zero and compared using greater-than. With **positive forward** view-space distance `z`, near plane `n = 0.00072` and far plane `f = 13`, the stored depth is `−n/(f−n) + nf/((f−n)z)`. At the near plane it equals one, at the far plane zero. Floating-point resolution near zero helps retain separation between distant wall prints and their backing. The driver path can select a zero-to-one clip range. The fallback reconstructs depth in fragment shaders. Reprojection and postprocessing invert the same equation. Restore the conventional depth state before entering the studios.
5. Balanced and High reproject an earlier frame using the camera basis and motion. The shader constrains historical color to the current neighborhood and lowers trust on depth, motion or color disagreement. A jump larger than the history threshold, changed light, target resize or damage serial invalidates history. Performance skips the temporal pass.
6. Two reduced-size glow passes feed the final composite. [post.frag](shaders/post.frag) handles exposure, lens effects, ambient occlusion, reflections and phosphor by preset. Day’s bright contribution is `(2^(3(1−u)) − 1) / 7` for normalized elapsed daylight `u`. The remaining weight goes to Theater. Night selects its own mode. The visual fade is exponential while AI perception uses a separate lighting interpolation.
7. [HorrorRender](src/horror_render.cpp) draws a scare into an isolated stage and composites it before the UI. The gameplay camera, collision world and temporal history do not acquire a scare model. A defeat portrait uses the specimen studio once for the killer’s Attack clip.

The [shader walkthrough](docs/reference/08-Shaders.md) identifies every pass and helper. For a rendering change, compare a quiet static view, camera motion, a broken and repaired prop and an abrupt night transition. A stationary screenshot alone misses history artifacts.

## Crossing the audio thread boundary

The SDL callback receives raw bytes, interprets stereo float samples and passes `bytes / 8` frames to `Audio::render`. A 512-frame request at 48 kHz represents roughly 10.67 ms. There is no requirement that a callback coincide with a 120 Hz tick. The main thread owns spatial decisions. The callback owns oscillator phases, filtering, active voices and delay lines. Startup loads files before the device is unpaused.

| Publication mechanism | Producer and consumer | What can be lost |
|---|---|---|
| Packed control words | `Audio::update`, `flight`, `levels` and `Score::set` publish snapshots | Intermediate values can be superseded. Fields sharing a word are read together. Separate words do not form a transaction. |
| Atomic event mask | `event` sets a bit, `render` exchanges the mask with zero and `batch` applies priority | Multiple identical events within one callback interval coalesce. A transition can intentionally suppress a tap or warning. |
| Per-action mailboxes | `dispatch` stores the model and power, the callback exchanges each slot | Repeated commands for the same action can overwrite an unread value. |
| Wildlife ring | `play` writes a trigger, release-publishes the head and `render` acquire-loads it | One of 128 slots distinguishes full from empty, giving 127 usable entries. A full ring drops new requests. The mixer can also replace a playback voice. |
| Scare and audition commands | Two independent mailboxes and cursors use −2 for no new command and −1 for cancellation | The most recent command on each channel wins. A paused gameplay cursor survives a gallery audition. |

The wildlife receiver reads a packed distance and pan per species. A mono clip is interpolated at a varied rate, attenuated by distance and panned using square-root gains. Low-pass filtering increases with distance. A guide preview can continue while the world envelope fades. Hero samples are synthesized from short grains with separate control state for the character studio. The event rack has a sample-based debounce and a four-take bag so repeated menu actions sound different.

The score has two paths for changing arrangements. Pursuit and surrounded share a 144 BPM pulse, so switching at the next subdivision keeps the transport moving. Other changes fade through zero before resetting the transport. `Game::pressure` tests live opponents within 0.42 m and unobstructed contact, then projects bearings onto the player’s current walking plane. Two directions with dot product below −0.26 are separated by more than about 105 degrees and qualify as surrounded. `updateDanger` samples every six ticks. Dropping from surrounded waits 30 samples, or 1.5 seconds. Leaving an ordinary chase waits 55, or 2.75 seconds. This music state is distinct from the Director’s menace metric.

During a full-volume scare the music gain target falls to 17%. A silent scare does not request this attenuation. The room mix uses separate delay taps of 1,399 and 2,131 samples with cross-feedback. Interface events and stereo stingers are inserted after the room pause envelope so each can follow its own playback rules. The final per-channel soft limiter is `x / (1 + abs(x))`. Avoid allocating, loading assets, waiting on a lock or querying actor geometry in this path.

## Tests and experiments

### Why some tests are compiled into the executable

The entry point includes [integration.hpp](tests/integration.hpp), [guide.hpp](tests/guide.hpp) and [survival.hpp](tests/survival.hpp). Their templated helpers receive synthetic key and draw callbacks, allowing the smoke test to drive the same pages and render passes as live play. `exerciseMenus` exercises interaction and setup, `exerciseFlight` covers movement gestures, `exerciseGuide` checks gallery paths and `exerciseSurvival` covers the live-mode transitions. The smoke draw reads pixels and checks contrast and submitted geometry. These assertions catch an empty frame but cannot judge image quality.

The headless lab also uses code under `tests/`. `loadRoom` decodes the production collision data, `check` raises a failed invariant, and [PlayerBot](tests/player_bot.hpp) owns one policy and random stream per trial. Its nested `Ability` records describe reaction and aiming ability. `random` and `sign` produce policy-local variation. `jump` and `trigger` press and release the controls. `observe` samples the world, `track` limits aim movement, `roam` steers when there is no acquired target and `wantTrait` gates class use. `attack` and `release` manage weapon decisions. `step` combines those pieces, handles a scare’s interruption of observations and advances one real simulation step on a `World` with no renderer, sound or settings. Removing the test headers from a source distribution breaks the normal build.

### A reproducible first debugging run

Run these from a built Ubuntu checkout. Use a fresh directory for observations. An absolute capture path avoids confusion about the working directory.

```sh
mkdir -p Build/Ubuntu/observations
./Build/Ubuntu/HouseRunner --play --character 6 --travel 2 --size 960x540 \
  --capture "$PWD/Build/Ubuntu/observations/quarry.ppm"
./Build/Ubuntu/HouseRunner --balance medium --character 6 --profile ordinary \
  --runs 4 --seed 31001 --minutes 2 --cycle 30,30,30 \
  > Build/Ubuntu/observations/serial.csv
./Build/Ubuntu/HouseRunner --balance medium --character 6 --profile ordinary \
  --runs 4 --seed 31001 --minutes 2 --cycle 30,30,30 --jobs 2 \
  > Build/Ubuntu/observations/parallel.csv
cmp Build/Ubuntu/observations/serial.csv Build/Ubuntu/observations/parallel.csv
```

The capture command records a single view after six rendered frames. A two-minute pilot on the 90-second cycle can cross dawn if the bot survives. The comparison asks for equal rows under different POSIX worker counts on the same build. `parseLab` validates seed arithmetic. Trial index `i` selects `seed + stride × i` and, without an explicit character, `i mod heroCount`. Workers handle interleaved trial indices and the parent reads the corresponding temporary streams in original order. Windows executes these trials sequentially. A fixed seed does not guarantee identical outcomes across compilers, floating-point libraries and random-distribution implementations.

**Observed Ubuntu check for this guide.** The capture produced a 960 × 540 binary PPM. The one-worker and two-worker outputs matched byte for byte. In seed order the four runs recorded 21, 16, 34 and 9 kills. Seed 31002 ended at 43.63333 seconds. The other three reached the 120-second cap. This small test checks reproducibility of the example on the local build. It cannot estimate human survival or portability across different compilers.

Each lab row checks `damage = 100 + actual healing − final HP`. A row ending at the time cap is a censored observation. Keep it distinguishable from death. [Balancing methods](05-Balancing-Methods.md) explains the statistical consequences. [encounter_study.py](tools/encounter_study.py) validates rows, pairs runs by seed and roster identity, computes changes and renders the comparison. [director_trace.cpp](tools/director_trace.cpp) captures case-level evidence that aggregate kill counts miss.

### Choose a test by the failure

| Symptom | First check | Follow the state |
|---|---|---|
| Player falls through a wedge or reappears inside a cabinet | [motion_test.cpp](tests/motion_test.cpp) and [trait_test.cpp](tests/trait_test.cpp) | Compare predicted and corrected centers, permanent floor and phase entry. |
| A delayed cast damages a repaired wall | [durability_test.cpp](tests/durability_test.cpp) and [combat_test.cpp](tests/combat_test.cpp) | Inspect `pending`, `lastVolley`, `Integrity::casts`, `serial` and the shared removal mask. |
| Monsters accept reports but never arrive | [navigation_test.cpp](tests/navigation_test.cpp), [climb_test.cpp](tests/climb_test.cpp), [director_test.cpp](tests/director_test.cpp) | Compare the snapped goal, room revision, current waypoint, stall timer and personal evidence. |
| Custom clock changes the record or a pause consumes fuel | [session_test.cpp](tests/session_test.cpp) and [pacing_test.cpp](tests/pacing_test.cpp) | Compare `prefs.cycle`, `run.clock`, `run.ticks` and actual play steps. |
| Screen flickers or a marker drifts | [prints_test.cpp](tests/prints_test.cpp), [cycle_lighting_test.cpp](tests/cycle_lighting_test.cpp), [minimap_test.cpp](tests/minimap_test.cpp) | Inspect depth convention, history sequence, viewport, lens warp and submitted UI coordinates. |
| Character assets drift after export | [validate.cpp](tools/heroes/validate.cpp), [actions.cpp](tools/heroes/actions.cpp), [validate_fauna.py](tools/fauna/validate_fauna.py) | Compare roster names, target part indices, profiles, sample counts and unit conversion. |
| The build reports that the simulation must not depend on something, or the lab and the game disagree | [world_test.cpp](tests/world_test.cpp) | Compare the signals a run sends with what `Game::on` does. Nothing there may change the outcome. |
| A menu cue interrupts a scare or score | [event_audio_test.cpp](tests/event_audio_test.cpp), [scare_audio_test.cpp](tests/scare_audio_test.cpp), [soundtrack_test.cpp](tests/soundtrack_test.cpp) | Separate command publication, voice selection, playback cursors and gain envelopes. |
| A click, F11 or a saved preference is lost | [controls_test.cpp](tests/controls_test.cpp) | Compare `run.skills`, `primaryQueued`, `secondaryQueued`, `page` and `unsaved`. |
| Preferences reset or a driver switch loops | [settings_test.cpp](tests/settings_test.cpp), [gpu_test.cpp](tests/gpu_test.cpp), [startup_test.cpp](tests/startup_test.cpp) | Compare the temporary profile, inherited environment, requested adapter and actual renderer. |

### Extension checklist for a new playable character

1. Append a `CharacterInfo` and select an existing class. Preserve all current IDs. Add an explicit migration if changing the serialized meaning of a model.
2. Connect the procedural builder in `Beast::update`, choose millimetre dimensions, register stable attachment order and add portrait heights and flight widths. Capture and export the updated [hero workshop](tools/heroes/README.md).
3. Add the primary and alternate cases, audit trigger-time snapshot handling and add the ultimate footprint. Update [attack hints](src/attack_hints.hpp), [skill icons](src/skill_icons.hpp), roster descriptions and CLI bounds. The helper branch for IDs at or above ten needs particular attention if the new character belongs to Kaiju. Carry any damage and radius bonuses into **every** generated delayed strike.
4. Add the matching [hero sound](src/hero_audio.hpp) data, [score theme](src/score.hpp) and audition support. Keep count checks and all indexed lookup tables in sync.
5. Exercise idle, locomotion, flight, attack, trait, ultimate and overlapping action layers. Check small and large colliders, the studio and world scales, menu return and a saved-profile reload. Run combat, asset and interface tests, then compare a fixed set of seeded lab trials and review actual play.

For the changed shelf example, the acceptance condition spans several systems. The next camera ray and the next weapon ray must agree with the rendered opening. A planner may still choose a detour, but it must consult the surviving contributors. The same click cannot repeatedly charge the same structural pool. A later kill can restore the current player’s tools exactly once. These are the contracts to preserve when optimizing or replacing individual systems.

## Build tools and release data flow

The [step-by-step build guide](06-Build-TheGame-.md) is the installation path. For maintainers, the important distinction is between restoring a checked-in binary asset, compiling the game and packaging its runtime dependencies.

| Entry point | Inputs, outputs and implementation decisions |
|---|---|
| [Build/unpack_room.py](Build/unpack_room.py) | `valid` reads the mesh in 1 MiB blocks and checks SHA-256. `main` accepts an existing matching file or streams the one named member from `assets/room.zip` into a temporary file beside the destination. It verifies the checksum before `os.replace` and removes leftovers on failure. A changed mesh requires an updated digest, the matching archive and a fresh navigation bake. |
| [CMake project](CMakeLists.txt) and [Ubuntu rules](Build/Ubuntu.cmake) | All platforms share two C++17 static libraries: `simulation` for the rules and `engine` for everything around them. Both turn off fused multiply-add with `-ffp-contract=off`, so Clang rounds as GCC does and points on a grid cell edge stay on the same side. Keeping `main.cpp` separate lets the test programs supply their own entry points. Linux links the SDL2 and GL runtime libraries. The build tree links to the original data directories so a new export is visible on the next launch. |
| [Windows rules](Build/Windows.cmake) and [SDL helper](Build/windows_sdl.py) | Both UCRT64 and the [cross toolchain](Build/mingw64.cmake) compile the icon and version resource. The helper verifies the archive digest before extracting the x64 static library. The linker includes the compiler runtimes and SDL. The executable still needs its adjacent data folders and a desktop GL driver. |
| [Apple rules](Build/Apple.cmake) and [Mac launcher](Build/build-mac.sh) | A native arm64 configuration fetches pinned SDL sources, links the static library and system OpenGL framework, and builds the app. CMake stages the resources before ad hoc signing, checks the signature and verifies the CPU architecture. |
| [Resource staging](Build/stage.py) and [CTest suite](Build/Tests.cmake) | The Windows game and Mac bundle receive the runtime files without the compressed mesh. Ubuntu tests reuse the library objects, replay full sessions, compare worker counts and exercise graphics and startup. |
| [Build/package_game.py](Build/package_game.py) | Select a platform-specific archive name, include launch instructions and the SDL notice, and gather either the executable and data trees or the verified app bundle. The runtime package carries the expanded room and avoids a duplicate compressed copy. Symlinks are rejected and the completed ZIP is read back for integrity. ZIP validation establishes file integrity only. Test each binary on its target OS. |
| [tools/navigation/bake.cpp](tools/navigation/bake.cpp) | Intersect collision triangles with candidate voxels, record per-piece occupancy and support, verify geometry and connectivity and write the versioned grid. The check mode compares the result with existing data. |
| [Hero workshop](tools/heroes/README.md), [wildlife tools](tools/fauna/README.md), [scare tools](tools/horror/README.md) and [sound tools](tools/audio/README.md) | Separate authoring pipelines produce the banks and clips consumed at runtime. Preserve artist edits in copies before rerunning scene construction. A normal code rebuild consumes exported files directly. |

A source review should check the expanded room hash, the behavior of a clean build without an existing `room.d3`, and a launch from outside the installation directory. A release review adds an extracted-package start, a real input and audio test, and an explicit check that a user’s existing settings remain readable.
