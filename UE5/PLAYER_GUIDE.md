# HouseRunner UE5 Rebuild v0.9.0 player guide

This guide covers the [Windows 64-bit Development build](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.9.0). The [Ubuntu and macOS ports](README.md#ubuntu-and-macos-builds) are in development. Neither has a verified download for players.

**Both modes have sudden close-ups, flashes and loud sounds.** Before playing, open **Controls & audio** and adjust **Jump scares**. At zero volume the visuals still appear. They can briefly obscure your view but deal no damage.

## Start on Windows

* **Packaged game** — Extract the entire Windows folder to a writable location and run the top-level `HouseRunner.exe`. Keep `Engine`, `HouseRunner` and all loose files under `HouseRunner/Content/RunnerData` together. The optional `Play-1920x1200.cmd` launcher requests a 1920 × 1200 window for this session without replacing your saved size.
* **Built source project** — Open `HouseRunner.uproject` in Unreal Engine 5.9 and choose **Standalone Game** from the Play menu. In Play in Editor, click the viewport for focus, use **P** to pause and **Shift+F1** to release the mouse. The editor can intercept **Esc** and other shortcuts.

Check **Graphics → Detail preset** before you start. A fresh profile selects **Balanced**. On a 4 GB GPU, choose **Performance**. Balanced and High can exceed the memory budget even with reduced settings.

## First flight

1. On the title screen use **Left / Right** to browse the 33 heroes. Start with Cindercrest, choose **Exploration** with **Up / Down** and press **Enter**.
2. Look around the coffee table with the mouse. Walk with **WASD** and sprint with **Shift**. Toggle **E** near a wall to grip it.
3. Tap **Space** twice in quick succession and **hold the second press** to fly. Hold **Left Ctrl** while flying to hover. Release **Space** to descend. A quick second tap gives you a double jump.
4. Aim at a piece of furniture. Hold **left mouse** to charge, then release to fire. Try **right mouse** for the secondary attack, **X** for the ultimate and **middle mouse** for your class skill. Tough surfaces can take several hits. **T** restores the room and returns you to your last landmark.
5. Press **M**, then **8** to visit the kitchen. Press **C**, select class **5**, choose Quarry and press **Enter**. Try the core drill on a shelf.

## Default controls

| Action | Input |
|---|---|
| Move, sprint, wall grip | WASD, Shift, E |
| Look and change camera distance | Mouse or arrow keys, mouse wheel |
| Jump, fly, hover | Space, double-tap and hold Space, add Left Ctrl |
| Primary and secondary attacks | Left mouse or Q, right mouse or Z |
| Ultimate and class skill | X, middle mouse |
| Characters and apartment map | C, M |
| Respawn and restore apartment in Exploration | R, T |
| Bright, Theater and night vision in Exploration | 1, 2, 3 |
| Toggle HUD, FPS, detail preset | H, F3, F4 |
| Sound, VSync, lens blur | J, V, B |
| Toggle borderless fullscreen | F or F11 |
| HouseRunner console | F2 or backquote |
| Pause or resume | Esc or P |
| Return to title, open Field guide or quit while paused | Backspace, G, K |

**Controls & audio** also adjusts mouse speed, music and effects. Select a binding and press **Enter**, then a supported key or the middle or side mouse button. The left and right mouse attacks are fixed. Assigning an occupied key swaps the two actions. **Esc** cancels a pending assignment. **F1** restores the default bindings.

## Exploration

Fly as long as you like and use attacks and class skills without cooldowns. Wildlife starts disabled. Knock out a support to bring down objects resting on it. Loose fragments tumble without blocking your path and disappear within 12 seconds of play. Press **R** to respawn at your last landmark or **T** to repair the room and return there.

Travel by clicking a pin on the **M** map, using **1–9** with the map open, or pressing the corresponding number pad key during play. The destinations in order are living room, coffee table, sofa passage, plant cart, work desk, TV console, espresso bar, kitchen and pantry.

## Survival and records

Choose **Survival** on the title screen. Select a difficulty and press **Enter**, or use the number keys below to start immediately. Survive as many days as you can. Break line of sight and change direction to shake the pack.

| Key | Difficulty | Hunters | Starting HP per hunter | HP recovered per kill | HP recovered at dawn |
|---|---|---:|---:|---:|---:|
| 1 | Easy | 10 | 120 | 1 | 20 |
| 2 | Medium | 25 | 160 | 1 | 15 |
| 3 | Hard | 40 | 200 | 0 | 15 |

A full tank lasts four seconds in ordinary powered flight. Sprinting in flight spends fuel faster. If the tank empties, wait for a full recharge and double-tap **Space** again, holding the second press. A kill refreshes your attacks, class skill and fuel at every difficulty. Defeated hunters can return at dawn.

Your maximum health is 100 HP. Dread call and Second sun share a daily healing allowance of 35 HP. Kills and dawn recovery are separate from that allowance.

The clock controls the light. Press **3** to switch between white and green night vision. Use **M** to check your position. Travel, manual respawn and apartment repair are disabled during the hunt.

For a personal best, keep **5 minutes of day, 3 of afternoon and 2 of night**, normal game speed and **100%** body size and hitbox. Return to reachable space if the roof warning appears. Ten seconds out of reach across a run makes it unranked.

To try a custom cycle, use **Tab** on the Survival setup page to select the clock. Select a phase with **Up / Down** and adjust it with **Left / Right** from 30 seconds to 20 minutes in 30-second steps. **F1** restores the standard clock.

When defeated, choose **Try again** or press **Esc** to return to the title. If **BEST NOT SAVED** appears, stay on that screen while the game retries. Your local profile stores settings and the best time in whole seconds for each difficulty. Look for `HouseRunner/demo3.conf` under the game's Unreal `Saved` directory. An active run ends when you leave. You cannot reload it later.

## Characters and Field guide

Press **C** and use **Left / Right** or **1–8** to select a class. **Up / Down** picks a hero. Drag the model to rotate it. **Space** previews flight, **Page Up / Down** cycles sounds and **H** reveals the hitbox. Bracket keys change body size (50–200%) and **minus / equals** change hitbox size (75–125%). Press **Enter** to equip. If the new body will not fit, move into open space first.

| Class | Skill | When to use it |
|---|---|---|
| 1 · Kaiju | Titan surge | Before a wide attack for extra reach and damage |
| 2 · Cthulhu Creature | Dread call | Stun nearby hunters in sight and recover health |
| 3 · Robot | Overclock | Recharge after spending fuel and weapons |
| 4 · Fantasy Creature | Second sun | Recover health and fly without using fuel |
| 5 · War Marine | Bulwark | Block a lunge with a five-second shield |
| 6 · Aliens | Veil | Slip away silently until you attack |
| 7 · Ghost | Phase walk | Cross an obstacle and reach clear space before it expires |
| 8 · House Pet | Zoomies | Break a slow, run faster and jump higher |

Press **G** on the title or pause screen for the **Field guide**. Choose one of 40 species with **Up / Down** and press **1–6** to inspect Rest, Patrol, Alert, Chase, Attack and Hurt. **Tab** opens the 30 jump-scare previews. Use the arrows to choose one and press **Enter** to preview it. **Esc** stops a preview.

## Display and performance

**F3** shows recent average FPS, frame time, actual output size and the active preset. Windows can shrink large windows to fit the desktop. Borderless fullscreen uses desktop resolution. The 3D scene can render at a different resolution from the interface. Set any GPU preference in Windows before launch.

**F4** cycles the presets. Their memory targets are estimates. Performance targets 3–4 GB and skips lens blur even when **B** is on. Balanced targets 8 GB and adds indirect light and reflections. High targets 12–16 GB with finer lighting and reflective glass. A preset change can cause a long stall. If performance stays poor, choose Performance and restart the game.

## HouseRunner console

During play, press **F2**, type `help` and press **Enter**. **Up / Down** recalls previous commands. **F2** or **Esc** resumes play. **F12** is reserved for Unreal's console in standalone Development builds.

* Use `status` to check your position and damage to the room, or `locations` to list landmarks.
* In Exploration, try `goto 8`, `fauna on` or `fauna off`. The command `fauna reset` also repairs the apartment and returns you to your last landmark.
* In Survival, use `director on` to inspect the hunt and `director off` to hide the overlay. The game locks travel, manual respawn, repair, console blasts and changes to the hunter population. Playing at a changed `timescale` invalidates the run for records.
