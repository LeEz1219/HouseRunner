# HouseRunner v0.9.0 · UE5 Rebuild release notes

**Windows x64 · Unreal Engine 5.9.0 · Development configuration**

The [published v0.9.0 release](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.9.0) provides the Windows Development build and checksum. The [Ubuntu and macOS port work](UE5/README.md#ubuntu-and-macos-builds) is experimental and separate from the published release. Its gameplay code passes the [standalone tests](UE5/VERIFICATION.md#ubuntu-and-macos-checks) on Ubuntu x86-64 and Apple silicon. Neither platform has a verified playable build.

[Overview](README.md) · [Player guide](UE5/PLAYER_GUIDE.md) · [Build and package](UE5/README.md) · [Verification and limits](UE5/VERIFICATION.md)

## What changed

* The apartment is now a native Unreal level. Fly between shelves, grip walls, break supports and watch Chaos simulate the fragments. Press **T** in Exploration to restore the room.
* The apartment includes new clothing on the sectional and dining chairs, plus 25 pin-up posters at 24 locations. Spatial audio places wildlife and impacts in the room.
* **Graphics** offers Performance, Balanced and High presets. **F3** displays the actual output size, recent FPS and frame time. **F4** changes the preset during play.

## What you can play

Choose from 33 heroes in eight classes. Exploration gives you unlimited flight and nine travel destinations. Survival pits you against 10, 25 or 40 hunters and locks travel, repairs and manual respawns. Keep the standard clock, game speed, body size and hitbox for local records. The Field guide covers 40 species and 30 scare previews.

**Content advisory** — The apartment includes lingerie and pin-up illustrations. Both modes include flashes, sudden close-ups and loud scares. Turning down **Jump scares** leaves the visuals active.

## Windows requirements and limits

Use a DX12 / Shader Model 6 capable system. Extract the complete package and start the top-level `HouseRunner.exe`. The game needs the loose `HouseRunner/Content/RunnerData` files alongside the cooked content. The UE prerequisite installer is omitted.

Fresh profiles select Balanced. Choose **Performance** on a 4 GB GPU. Higher presets can exceed the available video memory and sustained frame rates vary with hunter count. The [verification report](UE5/VERIFICATION.md) separates current checks from earlier hardware measurements.

## Source changes after the v0.9.0 package

These changes are in the source only. The published Windows ZIP does not contain them.

* **One seed, one run.** Hunters, debris and contacts now follow the same course under every compiler and system tested so far. The simulation has its own [sine, cosine, arctangent, exponential and hypotenuse](UE5/Source/HouseRunner/Private/Game/steady.hpp), draws random numbers in a fixed order and breaks ties by index. Results for a given seed differ from the published package. Damage, speeds, hunter HP and timers are unchanged.
* **Clang builds.** Four parameters that shadowed other names are renamed.
* **Presets on Ubuntu and macOS.** The game reads graphics memory from Vulkan, or budgets two thirds of the shared memory on Apple silicon. Before this, every card would have used the reduced settings. Windows is unchanged.
* **Checks.** The [standalone tests](UE5/VERIFICATION.md#standalone-checks) reject shadowed names, compare the simulation math with a checksum and can replay the ranked day.

Ubuntu and Apple silicon gave [the same replay](UE5/VERIFICATION.md#one-replay-on-every-host). The changed source has not been compiled in Unreal on any system yet.

---

## HouseRunner v0.2.0 · SDL2 and OpenGL

The following notes, platform checks and launch options belong to the v0.2.0 CMake and SDL/OpenGL game. They establish no platform support for the UE5 Rebuild.

[Build v0.2.0 from source](06-Build-TheGame-.md) · [Player guide](02-Game-Guide.md) · [Regression tests](tests/review_test.cpp)

### Changes in v0.2.0

- **Survival records.** Keep the standard clock, speed, body and hitbox for a record. Ability use counts even between simulation steps. A countdown appears during flight and on foot where hunters cannot follow above the roof. Ten cumulative seconds there mark the run unranked.
- **Saving.** A failed write shows **BEST NOT SAVED**. The game retries every two seconds outside active play and again on exit. A returning profile keeps the higher score per difficulty and includes edits made while it was unavailable. Existing profiles use the same version 6 format.
- **Hunting.** Flyers can pursue through roof openings and reach the kitchen perimeter. A stalled hunter tries a route and can hand off the chase. Dropping within striking range lets it react again. Reinforcements check where a nest actually lands after a support breaks.
- **Combat.** Secondary pulses and Volta's chain hops respect cover at impact. Breaking a blocker can open a path for the next hit. A new secondary or Veil clears a waiting secondary input.
- **Interface.** F11 works in the console. The idle scare guide follows window resizes.

### Changes after v0.2.0

These changes were recorded in the SDL/OpenGL source after the v0.2.0 release.

- **Defeat card.** It ignores Enter, Space and clicks for its first 0.6 seconds, so a last jump or shot cannot skip it.
- **Charged shots.** With the primary held on two buttons, the shot leaves when the last one is released.
- **Dawn and reinforcements.** Fallen animals return only where you cannot see them. The check now covers the widest supported view.
- **Launch options.** Options such as `--mute` or `--size` no longer end up in the saved profile.
- **Captures and console.** A relative `--capture` path is written in the folder you launched from. `HRBlast` reads its radius in millimetres however it is capitalized.
- **Same rounding on every compiler.** Clang no longer merges a multiplication and an addition into one rounding. A navigation grid rebuilt on a Mac now follows the same rules as the supplied one. Simulated results on Macs can shift slightly.
- **Code structure.** Each page is its own object, each control is defined once, and the simulation is a separate library that runs without a renderer, sound or settings. These changes leave the gameplay alone. The [source guide](01-Source-Code-Deep-Dive.md#the-simulation-stands-alone) explains the layout.

### Verification for v0.2.0

At v0.2.0 the Linux Release build passed all 36 CTest entries, including 22 gameplay checks in `review_test`. On Hard seed 311, hunters defeated Cindercrest at both rooftop positions. The profile tests restored a 100-second Medium best and a 54-second Hard best after an outage, then verified that a new 160-second Medium time still wins. These are controlled simulation checks.

The v0.2.0 release notes recorded passes on Ubuntu, Windows and Apple silicon. The Mac job verified the app signature and captured a gameplay frame from the extracted app. Run `51199822334` is no longer available for inspection.

### Running v0.2.0

[Get the source](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip) and follow the [CMake instructions](06-Build-TheGame-.md). Windows builds have no publisher signature. Apple silicon builds use ad hoc signing without notarization.

Both modes include sudden close-ups, lighting changes and sharp sounds. The Jump scares slider in Controls & audio changes the volume. Visual scares remain active.
