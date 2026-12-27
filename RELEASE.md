# HouseRunnerV0.2.0 release notes

[Build v0.2.0 from source](06-Build-TheGame-.md) · [Player guide](02-Game-Guide.md) · [Regression tests](tests/review_test.cpp)

## Changes in v0.2.0

- **Survival records.** Keep the standard clock, speed, body and hitbox for a record. Ability use counts even between simulation steps. A countdown appears during flight and on foot where hunters cannot follow above the roof. Ten cumulative seconds there mark the run unranked.
- **Saving.** A failed write shows **BEST NOT SAVED**. The game retries every two seconds outside active play and again on exit. A returning profile keeps the higher score per difficulty and includes edits made while it was unavailable. Existing profiles use the same version 6 format.
- **Hunting.** Flyers can pursue through roof openings and reach the kitchen perimeter. A stalled hunter tries a route and can hand off the chase. Dropping within striking range lets it react again. Reinforcements check where a nest actually lands after a support breaks.
- **Combat.** Secondary pulses and Volta's chain hops respect cover at impact. Breaking a blocker can open a path for the next hit. A new secondary or Veil clears a waiting secondary input.
- **Interface.** F11 works in the console. The idle scare guide follows window resizes.

## Changes since v0.2.0

These are in the source on `main` and not in a numbered release yet.

- **Defeat card.** It ignores Enter, Space and clicks for its first 0.6 seconds, so a last jump or shot cannot skip it.
- **Charged shots.** With the primary held on two buttons, the shot leaves when the last one is released.
- **Dawn and reinforcements.** Fallen animals return only where you cannot see them. The check now covers the widest supported view.
- **Launch options.** Options such as `--mute` or `--size` no longer end up in the saved profile.
- **Captures and console.** A relative `--capture` path is written in the folder you launched from. `HRBlast` reads its radius in millimetres however it is capitalized.
- **Same rounding on every compiler.** Clang no longer merges a multiplication and an addition into one rounding. A navigation grid rebuilt on a Mac now follows the same rules as the supplied one. Simulated results on Macs can shift slightly.
- **Code structure.** Each page is its own object, each control is defined once, and the simulation is a separate library that runs without a renderer, sound or settings. These changes leave the gameplay alone. The [source guide](01-Source-Code-Deep-Dive.md#the-simulation-stands-alone) explains the layout.

## Verification

At v0.2.0 the Linux Release build passed all 36 CTest entries, including 22 gameplay checks in `review_test`. On Hard seed 311, hunters defeated Cindercrest at both rooftop positions. The profile tests restored a 100-second Medium best and a 54-second Hard best after an outage, then verified that a new 160-second Medium time still wins. These are controlled simulation checks.

The [v0.2.0 platform checks](https://github.com/LeEz1219/HouseRunner/actions/runs/51199822334) passed on Ubuntu, Windows and Apple silicon. The Mac job verified the app signature and captured a gameplay frame from the extracted app.

## Running the game

[Get the source](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip) and follow the [CMake instructions](06-Build-TheGame-.md). Windows builds have no publisher signature. Apple silicon builds use ad hoc signing without notarization.

Both modes include sudden close-ups, lighting changes and sharp sounds. The Jump scares slider in Controls & audio changes the volume. Visual scares remain active.
