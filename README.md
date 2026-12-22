# HouseRunnerV0.2.0

**33 playable heroes · 8 classes · 40 hunters · 30 jump scares**

[Download and play](#download-and-play) · [Model gallery](#model-gallery) · [Compile with CMake](#compile-with-cmake) · [Six guides](#six-guides) · [Wiki](https://github.com/LeEz1219/HouseRunner/wiki)

![Cindercrest hovering in the apartment on the HouseRunner title screen](docs/Title.jpg)

You’re a few millimetres tall on a coffee table. A mouse is hunting you. Do you fly for the kitchen, drill through the furniture, or switch to a ghost and walk through the wall?

In **Exploration**, take your time. Fly between nine landmarks, climb the walls, break a path through the apartment and press **T** to put it back together. In **Survival**, the light fades, the wildlife hunts in groups, and every dawn brings defeated creatures back. The Director sends hunters toward reports of your movement. Break sight, double back and listen for the search party.

## Download and play

**For v0.2.0**, [build the current source](#compile-with-cmake). Flying hunters can follow roof breaches, the HUD counts down time outside their reach, and the game retries failed record saves. See [what changed](RELEASE.md).

The ready-to-play ZIPs below are **v0.1.0**. Choose your platform and **extract the entire folder**. [v0.1.0 checksums](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/SHA256SUMS.txt)

| Computer | Download | Start the game |
|---|---|---|
| Ubuntu 24.04 x86-64 | [Ubuntu ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-Ubuntu-x86_64.zip) | Install `libsdl2-2.0-0 libgl1` and run `./HouseRunner` in the extracted folder. |
| Windows x64 | [Windows ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-Windows-x64.zip) | Open **HouseRunner.exe**. Keep the adjacent data folders. The EXE is unsigned. |
| Apple silicon Mac | [macOS ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-macOS-arm64.zip) | Open **HouseRunner.app**. The bundle is ad hoc signed without Apple notarization. |

If your system blocks the download, [compile a local copy](#compile-with-cmake). Both modes include sudden close-ups, lighting changes and sharp sounds. Lower **Controls & audio → Jump scares** before you start. This changes the volume. The visual scares still appear.

### Your first flight

1. Choose a hero with **Left** and **Right**. Press **Enter** on **Exploration**. Move with **WASD**, steer with the mouse and press **E** to grip a wall.
2. Tap **Space** twice and hold the second press to fly. Add **Left Ctrl** to hover. Press **M** to see where you landed.
3. Press **C** and pick **Quarry**. Hold the left mouse button, aim at a shelf and release the drill. Try the right button for a pile driver, **X** for Fault line and a middle click for Bulwark.
4. Ready for a hunt? Choose **Survival → Easy**. A kill refreshes your class skill. Save it for a tight corner or use it straight away to press the attack.

![A hunt at floor level with the Director overlay showing the pack’s orders](docs/Director.jpg)

Press **F2** and enter `director on` during Survival to see the hunt develop. The [player guide](02-Game-Guide.md) explains the controls, custom clock, damage, records and escape tactics.

## Model gallery

All **103 character designs** are shown below. Select a sheet to zoom in. The portraits use different scales so you can see the details. The [art workshop](03-Character-Art-Gallery.md) includes animation breakdowns, sound samples and export steps.

### 33 heroes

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

### 40 wildlife opponents

That blur over the table might be a housefly. The shape under it might be a black widow. In the **Field guide**, select a species and watch its six animation clips. Learn the moment a warning turns into a strike.

[![All 40 wildlife models, from the carpenter ant to the dwarf hamster](docs/HouseRunner-Fauna.jpg)](docs/HouseRunner-Fauna.jpg)

[Monster counterplay](02-Game-Guide.md#all-40-monsters) · [Wildlife workshop](03-Character-Art-Gallery.md#wildlife-workshop) · [Fauna.blend](tools/fauna/Fauna.blend)

### 30 jump-scare creatures

**Horror imagery below.** These close-ups can block your view, but they deal no damage. Open the **Field guide**, press **Tab** and choose a performance to preview its motion and sound while the game is paused.

[![All 30 in-game apparitions in three families of specters, undead and supernatural beasts](tools/horror/JumpScares.jpg)](tools/horror/JumpScares.jpg)

[Scare controls](02-Game-Guide.md#jump-scares) · [Animation and audio](03-Character-Art-Gallery.md#apparitions) · [JumpScares.blend](tools/horror/JumpScares.blend)

## Compile with CMake

[Ubuntu](#ubuntu) · [Windows](#windows) · [Apple silicon](#apple-silicon) · [Tests and packaging](#tests-and-packaging) · [Detailed CMake guide](06-Build-TheGame-.md)

HouseRunner uses C++17, SDL2 and desktop OpenGL. The [CMake project](CMakeLists.txt) selects the platform rules in [Build](Build). Allow a few gigabytes for tools and game data. Use CMake 3.20 or newer and Python 3.8 or newer. The game needs OpenGL 3.3 core on Ubuntu and Windows, or 4.1 core on Mac.

**Get the current source.** [Download the main branch ZIP](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip), extract it, then open a terminal in the folder containing **CMakeLists.txt**, **Build**, **src** and **assets**. With Git you can instead run these two commands.

```sh
git clone --depth 1 https://github.com/LeEz1219/HouseRunner.git
cd HouseRunner
```

Stay in the repository root. The first build verifies and expands `assets/room.zip`. Windows and macOS also download and verify SDL 2.32.10. All three Blender projects and the baked runtime data are included. You can build without installing an art editor.

### Ubuntu

Open Terminal in the source folder. Install the compiler, CMake, Python and the runtime libraries, then configure, compile, test and start the game.

```sh
sudo apt update
sudo apt install build-essential cmake python3 libsdl2-2.0-0 libgl1
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu -R smoke --output-on-failure
./Build/Ubuntu/HouseRunner
```

For later launches, `sh Build/run.sh` rebuilds changed files and starts the game. Try `sh Build/run.sh --windowed --size 960x540` for a smaller window. This build uses live links to the source data. Use the [packaging step](#tests-and-packaging) to make a portable copy.

### Windows

Install [MSYS2](https://www.msys2.org/) and open **MSYS2 UCRT64**. Run `pacman -Syu`. If it asks to close, reopen UCRT64 and repeat the update. Install the tools below. To enter your source folder, type `cd ` followed by a space, drag the folder into the terminal and press Enter.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
cmake -S . -B Build/Windows -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Windows --parallel 4
ctest --test-dir Build/Windows -R smoke --output-on-failure
./Build/Windows/HouseRunner.exe
```

Later, open **Build → Windows → HouseRunner.exe** from Explorer. The build copies the game data beside the EXE. Keep those folders together. For a Windows cross-build from Ubuntu, use [the MinGW toolchain instructions](06-Build-TheGame-.md#optional-windows-cross-build-on-ubuntu).

### Apple silicon

Open **Terminal** and run `uname -m`. It should print `arm64`. Install Apple's Command Line Tools with `xcode-select --install` and wait for the installer to finish. Check `python3 --version` and `cmake --version`. If needed, install [Python](https://www.python.org/downloads/macos/) and [CMake](https://cmake.org/download/). With Homebrew you can use `brew install cmake python`.

```sh
cmake -S . -B Build/Apple -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build Build/Apple --parallel 4
ctest --test-dir Build/Apple -R smoke --output-on-failure
open Build/Apple/HouseRunner.app
```

The shortcut `bash Build/build-mac.sh` also configures and builds the ARM64 app. CMake puts the resources inside the bundle before signing it locally and verifying the architecture. You can move the finished app into Applications.

### Tests and packaging

The **smoke** check starts two simulated runs. Look for `100% tests passed`. For a visual check, start Exploration, change heroes, fly to a landmark and return to the title. For an automated graphics test, close the game and run the command below in the same terminal.

| Platform | Hidden graphics test | Create a portable ZIP |
|---|---|---|
| Ubuntu | `./Build/Ubuntu/HouseRunner --test --size 640x360` | `python3 Build/package_game.py Ubuntu-x86_64` |
| Windows UCRT64 | `./Build/Windows/HouseRunner.exe --test --size 640x360` | `python Build/package_game.py Windows-x64` |
| Apple silicon | `Build/Apple/HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` | `python3 Build/package_game.py macOS-arm64` |

Find locally packaged ZIPs under `Build/dist`. After a code change, repeat the build and test commands. If memory runs low, use `--parallel 2`. For driver issues, long Mac software-rendering tests or an interrupted setup, see [troubleshooting](06-Build-TheGame-.md#troubleshooting). The [full Ubuntu test suite](06-Build-TheGame-.md#checks-for-maintainers) also checks navigation, combat, audio, settings and reproducible simulations.

## Six guides

| Open a guide | What you’ll find |
|---|---|
| [01 · Source code deep dive](01-Source-Code-Deep-Dive.md) | Follow a shot through the engine, with a [C++ symbol index](docs/reference/README.md) and [shader reference](docs/reference/08-Shaders.md). |
| [02 · Game guide](02-Game-Guide.md) | Controls, class skills, every opponent, jump scares, custom clocks and survival records. |
| [03 · Character art gallery](03-Character-Art-Gallery.md) | Blender models, rigs, animation, sound design and the proposed Unreal transfer workflow. |
| [04 · Game AI deep dive](04-GameAI-Deep-Dive.md) | Perception, Director pacing, navigation, climbing, runtime analysis and the limits of weighted search. |
| [05 · Balancing methods](05-Balancing-Methods.md) | Compare matched sessions, reproduce the bot studies and plan human playtests. |
| [06 · CMake build guide](06-Build-TheGame-.md) | Compile, launch, troubleshoot, run tests and package a copy on your computer. |

[Search the guides](https://leez1219.github.io/HouseRunner/) · [Contribute](CONTRIBUTING.md) · [Platform checks](https://github.com/LeEz1219/HouseRunner/actions/workflows/platforms.yml) · [Credits and licenses](NOTICES.md) · [Report a problem](https://github.com/LeEz1219/HouseRunner/issues)
