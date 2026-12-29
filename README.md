# HouseRunner v0.9.0 · UE5 Rebuild

**Windows 64-bit · Unreal Engine 5.9.0 · Development build**

Ubuntu and macOS ports are in development. Their gameplay code passes its tests on Ubuntu x86-64 and Apple silicon. Neither has a verified game package yet. For the Windows Development build and checksum, see [GitHub Releases](https://github.com/LeEz1219/HouseRunner/releases).

[Play on Windows](#play-on-windows) · [Six guides](#six-guides) · [Player guide](UE5/PLAYER_GUIDE.md) · [Build from source](UE5/README.md) · [Release notes](RELEASE.md) · [Verification](UE5/VERIFICATION.md) · [Wiki](https://github.com/LeEz1219/HouseRunner/wiki)

**v0.2.0 (C++/SDL2)** · [Main menu](#main-menu-and-survival) · [Model gallery](#model-gallery) · [Ubuntu and macOS builds](#compile-with-cmake)

A coffee table is a launch pad when you're only a few millimetres tall. Fly between the plant shelves, grip a wall to evade a hunter or break through a piece of furniture to open a shortcut.

![The apartment from above the table, with shelves, wall prints and the sectional](docs/ue5/apartment.png)

*Apartment map in the UE 5.9.0 editor. All four UE5 views on this page are 1280 × 800 editor captures with reduced rendering settings. Full High gameplay was not captured on the 4 GB GPU.*

## Six guides

| Open a guide | What you’ll find |
|---|---|
| [01 · Source code deep dive](01-Source-Code-Deep-Dive.md) | Follow a shot through the engine, with a [C++ symbol index](docs/reference/README.md) and [shader reference](docs/reference/08-Shaders.md). |
| [02 · Game guide](02-Game-Guide.md) | Controls, class skills, every opponent, jump scares, custom clocks and survival records. |
| [03 · Character art gallery](03-Character-Art-Gallery.md) | Explore Blender models, rigs, animation and sound design. Compare the [v0.9.0 character assets](UE5/Characters.md). |
| [04 · Game AI deep dive](04-GameAI-Deep-Dive.md) | Perception, Director pacing, navigation, climbing, runtime analysis and the limits of weighted search. |
| [05 · Balancing methods](05-Balancing-Methods.md) | Compare matched sessions, reproduce the bot studies and plan human playtests. |
| [06 · Build the game](06-Build-TheGame-.md) | Compile, launch, test and package v0.2.0 with CMake. See [UE5 builds](UE5/README.md) for v0.9.0. |

[Search the guides](https://leez1219.github.io/HouseRunner/) · [Development notes](DEVELOPMENT.md) · [Platform checks](UE5/VERIFICATION.md)

## Play on Windows

1. If you have the Windows package, extract the entire folder to a writable location. Run the **top-level `HouseRunner.exe`**. Keep `Engine`, `HouseRunner`, the packaged containers and the loose `HouseRunner/Content/RunnerData` files together. If you have source, follow the [UE5 build instructions](UE5/README.md).
2. Use a DX12 / Shader Model 6 capable system. The package omits the UE prerequisite installer. A new profile starts on **Balanced**. Choose **Graphics → Detail preset → Performance** on a 4 GB GPU. **F3** shows the preset, output size and recent frame rate.
3. Pick a hero with **Left / Right**, choose a mode with **Up / Down** and press **Enter**. Move with **WASD**, look with the mouse, sprint with **Shift** and grip walls with **E**. Double-tap **Space** and hold the second press to fly. Add **Left Ctrl** to hover.
4. Hold and release **left mouse** to fire. Try **right mouse** for a secondary attack, **X** for your ultimate and **middle mouse** for a class skill. **P** pauses. Open **C** for the roster and **M** for the map.

**Content advisory** — The apartment includes pin-up illustrations and lingerie. Both modes include sudden close-ups, flashes and loud scares. Lower **Controls & audio → Jump scares** before play. Muting that channel leaves the visual effects active.

## Two ways to play

* **Exploration** gives you unlimited flight, nine travel points and room repairs. Try **M**, then **8** to jump to the kitchen. Break a support, watch what falls and press **T** to restore the apartment.
* **Survival** pits you against **10, 25 or 40 hunters**. Fuel runs down, daylight fades and fallen hunters can return at dawn. Travel, manual respawn and repair are locked. Keep the standard clock, speed, body and hitbox for a ranked run. [See record rules and controls](UE5/PLAYER_GUIDE.md).
* Choose from **33 heroes in eight classes**. Press **G** at the title or pause screen to inspect the **40 wildlife species**. **Tab** opens the **30 scare previews**.

## Inside the apartment

The rebuild uses a native Unreal level, a swept movement sphere, destructible supports, Chaos fragments and spatial audio. The sectional carries two new five-piece lingerie sets. Each is attached to its supports and hides when they break. The apartment also has two dining-chair garments and **25 pin-up posters across 24 locations**.

| Garnet on the left cushion | Pearl over the folded blue fabric |
|---|---|
| ![Black balconette, red lace belt, tanga and stockings on the sectional](docs/ue5/garnet.png) | ![Ivory and blush set with a fan lace belt and stockings on the chaise](docs/ue5/pearl.png) |

![Marina, Sun Hat and Emerald pin-up prints by the plant corner](docs/ue5/corner.png)

*Marina, Sun Hat and Emerald. These editor views show the saved artwork and garment placement. In-game lighting and the player camera differ.*

[Art and materials](UE5/ArtDirection.md) · [Character rigs](UE5/Characters.md) · [Collision and fracture](UE5/Physics.md) · [Blender sources](UE5/BlendSources.md)

## Build status

Start with [UE5/HouseRunner.uproject](UE5/HouseRunner.uproject) and **Git LFS**. The apartment, meshes and large runtime banks must be present as real files before opening Unreal. The [Windows build guide](UE5/README.md) covers compilation, cooking and staging. [Verification and hardware limits](UE5/VERIFICATION.md) distinguishes release checks from earlier measurements. High can exceed the memory budget on smaller GPUs.

The [Ubuntu and macOS build instructions](UE5/README.md#ubuntu-and-macos-builds) cover Ubuntu x86-64 with Vulkan and Apple silicon with Metal. The standalone simulation passes with GCC and Clang on Ubuntu and [with Apple Clang on Apple silicon](https://github.com/LeEz1219/HouseRunner/actions/runs/52460915200), and a ranked day plays out [the same on both](UE5/VERIFICATION.md#one-replay-on-every-host). Both ports still need native Unreal builds and play tests. See the [verification record](UE5/VERIFICATION.md#ubuntu-and-macos-checks) for the limits of each test.

For [v0.2.0](DEVELOPMENT.md), the [build guide](06-Build-TheGame-.md) covers the root `CMakeLists.txt`, `src/` and SDL/OpenGL assets. The [CMake workflow](.github/workflows/platforms.yml) tests those builds separately from Unreal.

## HouseRunner v0.2.0 · C++/SDL2 and OpenGL

### Main menu and Survival

These five images appeared in the v0.2.0 README. The main menu, hero roster and wildlife sheet still show **v0.1.0**. Select any image to see it at full size.

| Main menu | Survival with the Director overlay |
|---|---|
| [![Cindercrest hovering in the apartment on the HouseRunner title screen](docs/Title.jpg)](docs/Title.jpg) | [![A hunt at floor level with the Director overlay showing the pack’s orders](docs/Director.jpg)](docs/Director.jpg) |

Choose a hero with **Left / Right** and press **Enter** on **Exploration** to try out their attacks. In **Survival**, press **F2**, type `director on`, then press **Enter** and **Esc** to [watch the hunters coordinate](02-Game-Guide.md#how-to-lose-a-hunter).

### Model gallery

**103 designs** · [33 playable heroes](#33-heroes) · [40 wildlife opponents](#40-wildlife-opponents) · [30 jump-scare creatures](#30-jump-scare-creatures)

The portraits use different scales to show detail. The [art workshop](03-Character-Art-Gallery.md) includes animation breakdowns, sound samples and export steps.

#### 33 heroes

Every hero and class skill is unlocked from your first run. Pick a character for their three attacks and a class for its shared trait. Switch with **C** during play.

[![All 33 hero models, grouped by eight classes with names and attacks](docs/Roster.jpg)](docs/Roster.jpg)

| Pick a class | Try this first |
|---|---|
| Kaiju | Use **Titan surge** before Cindercrest’s shockwave to reach a wider group. |
| Cthulhu Creature | Wait for several hunters to come into view, then use **Dread call** to daze them and recover health. |
| Robot | Spend your jet fuel and ultimate, then use **Overclock** to get them back faster. |
| Fantasy Creature | Trigger **Second sun** and fly out of trouble without spending fuel. |
| War Marine | Use **Bulwark** just before a lunge. It absorbs hits for five seconds. |
| Aliens | Activate **Veil**, turn a corner and hold your fire to stay hidden. |
| Ghost | Use **Phase walk** to cross an interior wall. Find open space before it ends. |
| House Pet | Try Biscuit’s bouncing ball, then use **Zoomies** to sprint clear of a slow. |

[All hero attacks](02-Game-Guide.md#all-33-heroes) · [Hero workshop](03-Character-Art-Gallery.md#hero-workshop) · [Players.blend](tools/heroes/Players.blend)

#### 40 wildlife opponents

That blur over the table might be a housefly. The shape under it might be a black widow. In the **Field guide**, select a species and watch its six animation clips. Learn the moment a warning turns into a strike.

[![All 40 wildlife models, from the carpenter ant to the dwarf hamster](docs/HouseRunner-Fauna.jpg)](docs/HouseRunner-Fauna.jpg)

[Monster counterplay](02-Game-Guide.md#all-40-monsters) · [Wildlife workshop](03-Character-Art-Gallery.md#wildlife-workshop) · [Fauna.blend](tools/fauna/Fauna.blend)

#### 30 jump-scare creatures

**Horror imagery below.** These close-ups can block your view, but they deal no damage. Open the **Field guide**, press **Tab** and choose a performance to preview its motion and sound while the game is paused.

[![All 30 in-game apparitions in three families of specters, undead and supernatural beasts](tools/horror/JumpScares.jpg)](tools/horror/JumpScares.jpg)

[Scare controls](02-Game-Guide.md#jump-scares) · [Animation and audio](03-Character-Art-Gallery.md#apparitions) · [JumpScares.blend](tools/horror/JumpScares.blend)

### Compile with CMake

**These steps build the v0.2.0 C++17 game with SDL2 and desktop OpenGL.** For the experimental Ubuntu and macOS ports of the [v0.9.0 UE5 rebuild](#build-status), use the Unreal instructions above.

[Ubuntu](#ubuntu) · [macOS on Apple silicon](#apple-silicon) · [Tests and packaging](#tests-and-packaging)

Download and extract the [v0.2.0 source ZIP at `63967d6`](https://github.com/LeEz1219/HouseRunner/archive/63967d6ba851093dbf852bfa38d20bf91465636b.zip). Use this snapshot in place of the `main` downloads in the older guides. To get the same snapshot with Git, start in a writable folder and create a new checkout.

```sh
git init HouseRunner-v0.2.0
cd HouseRunner-v0.2.0
git fetch --depth 1 https://github.com/LeEz1219/HouseRunner.git 63967d6ba851093dbf852bfa38d20bf91465636b
git checkout --detach FETCH_HEAD
```

Open a terminal in the folder containing [`CMakeLists.txt`](https://github.com/LeEz1219/HouseRunner/blob/63967d6ba851093dbf852bfa38d20bf91465636b/CMakeLists.txt), [`Build/`](https://github.com/LeEz1219/HouseRunner/tree/63967d6ba851093dbf852bfa38d20bf91465636b/Build), `src/` and `assets/`. Run all remaining commands there.

Allow a few gigabytes of free space. Use **CMake 3.20+** and **Python 3.8+**. The first build extracts `room.d3` from `assets/room.zip` and verifies its checksum. The snapshot includes the game data and Blender projects. You can build without Blender, Unreal Engine or Git LFS.

#### Ubuntu

Use a 64-bit Intel or AMD PC (`uname -m` should print `x86_64`) with OpenGL 3.3 core. In the [v0.2.0 source folder](#compile-with-cmake), install the build tools and runtime libraries, then configure, compile, test and launch.

```sh
sudo apt update
sudo apt install build-essential cmake python3 libsdl2-2.0-0 libgl1
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu -R smoke --output-on-failure
./Build/Ubuntu/HouseRunner
```

For later launches, `sh Build/run.sh` rebuilds changed files and starts the game. Try `sh Build/run.sh --windowed --size 960x540` for a smaller window. Keep the source folder in place because the build links to its assets, fonts and shaders. [Package a ZIP](#tests-and-packaging) to move the game.

#### Apple silicon

Use a Mac with an M-series chip and OpenGL 4.1 core. In a native Terminal, `uname -m` should print `arm64`. If it prints `x86_64`, reopen Terminal with Rosetta disabled. Run `xcode-select --install` if you need Apple’s Command Line Tools and wait for installation to finish.

Check `clang++ --version`, `python3 --version` and `cmake --version`. With Homebrew, use `brew install cmake python` if needed. If you installed CMake.app in Applications, run `export PATH="/Applications/CMake.app/Contents/bin:$PATH"`.

From the [v0.2.0 source folder](#compile-with-cmake), target macOS 12.0 on ARM64. Stay online the first time you run CMake so it can download and verify SDL 2.32.10.

```sh
cmake -S . -B Build/Apple -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build Build/Apple --parallel 4
ctest --test-dir Build/Apple -R smoke --output-on-failure
open Build/Apple/HouseRunner.app
```

The shortcut `bash Build/build-mac.sh` also configures and builds the app. CMake bundles the resources, signs the app locally and verifies the signature and ARM64 architecture. You can move the finished app to Applications.

#### Tests and packaging

The **smoke** test runs two simulations. Look for `100% tests passed`. To check graphics, start Exploration, switch heroes, fly to a landmark and return to the title. Close the game before running the optional hidden graphics test or packaging a copy from the source folder.

| Platform | Hidden graphics test | Create a portable ZIP |
|---|---|---|
| Ubuntu | `./Build/Ubuntu/HouseRunner --test --size 640x360` | `python3 Build/package_game.py Ubuntu-x86_64` |
| Apple silicon | `Build/Apple/HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` | `python3 Build/package_game.py macOS-arm64` |

Find the ZIP in `Build/dist/`. After editing code, repeat the build and test commands. If memory runs low, use `--parallel 2`. See the v0.2.0 guide for [troubleshooting](https://github.com/LeEz1219/HouseRunner/blob/63967d6ba851093dbf852bfa38d20bf91465636b/06-Build-TheGame-.md#troubleshooting) and the [full Ubuntu test suite](https://github.com/LeEz1219/HouseRunner/blob/63967d6ba851093dbf852bfa38d20bf91465636b/06-Build-TheGame-.md#checks-for-maintainers).

---

[Contribute](CONTRIBUTING.md) · [Credits and licenses](NOTICES.md) · [Report a problem](https://github.com/LeEz1219/HouseRunner/issues)
