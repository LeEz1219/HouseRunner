# HouseRunnerV0.1.0

[Download the game](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.1.0) · [Read the wiki](https://leez1219.github.io/HouseRunner/) · [Player guide](docs/02-Game-Guide.md) · [Build from source](docs/06-Build-TheGame-.md) · [Release checks](RELEASE.md)

![HouseRunner title screen with Cindercrest hovering above the apartment](docs/Title.jpg)

A kitchen doorway is a flight path. A coffee table is a cliff you can break through. In **Exploration**, try all 33 heroes, take apart the furniture and rebuild the room. In **Survival**, live through a changing day and night while 40 species of hunters search the apartment. Every dawn gives you another chance and brings fallen wildlife back.

**Content note.** Both modes include sudden close-ups, lighting changes and sharp sounds. Lower **Jump scares** in **Controls & audio** before starting to reduce their volume. The 30 visual scares still appear and deal no damage.

## Play

Extract the whole ZIP and keep its contents together. Choose a download for your computer.

| System | Download | Start |
|---|---|---|
| Ubuntu x86-64 | [Ubuntu ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-Ubuntu-x86_64.zip) | Install `libsdl2-2.0-0 libgl1` and run `./HouseRunner`. |
| Windows x64 | [Windows ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-Windows-x64.zip) | Open **HouseRunner.exe**. The executable is unsigned. |
| Apple silicon | [Mac ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-macOS-arm64.zip) | Open **HouseRunner.app**. The app is ad hoc signed and has no Apple notarization. |

If your OS blocks the downloaded app, use the [local build instructions](docs/06-Build-TheGame-.md). The [source ZIP](https://github.com/LeEz1219/HouseRunner/releases/download/v0.1.0/HouseRunnerV0.1.0-Source.zip) includes the code, game data, Blender files, tests and guides.

**First flight.** Use Left and Right on the title screen to choose a hero. Press Enter on Exploration. Walk with WASD, look with the mouse and tap Space twice, holding the second press to fly. Add Left Ctrl to hover. Press C to try another character, M for the map and Esc to pause. Use the left and right mouse buttons to attack, X for your ultimate and the middle button for your class trait.

**First hunt.** Pick Survival → Easy. Break sight at a corner, change direction and listen. The Director can send investigators to your last reported area. A creature still needs local evidence to pursue you. Open F2 and enter `director on` to watch the encounter change.

![The Director follows a pursuit under the furniture](docs/Director.jpg)

## Guides

| Guide | What you can do |
|---|---|
| [01 · Source code deep dive](docs/01-Source-Code-Deep-Dive.md) | Trace a shot through the engine. Look up [C++ symbols](docs/reference/README.md) and [shader passes](docs/reference/08-Shaders.md). |
| [02 · Game guide](docs/02-Game-Guide.md) | Learn movement, class abilities, survival records, enemies, jump scares and controls. |
| [03 · Character art gallery](docs/03-Character-Art-Gallery.md) | Inspect the 103 designs, rebuild banks, audition sounds and plan an Unreal transfer. |
| [04 · Game AI deep dive](docs/04-GameAI-Deep-Dive.md) | Follow radio reports, local perception, pathfinding and climbing. Reproduce the search experiments. |
| [05 · Balancing methods](docs/05-Balancing-Methods.md) | Compare cohorts and censored survival times. Test proposed tuning changes against the bot studies. |
| [06 · Build the game](docs/06-Build-TheGame-.md) | Compile, launch, troubleshoot and test on each supported platform. |

## Work with the game

From a source checkout on Ubuntu, install `build-essential python3 libsdl2-2.0-0 libgl1` and use `sh run.sh`. On Windows use MSYS2 UCRT64 with Make, Python and GCC, then `make -f windows.mk -j4`. On an Apple silicon Mac with the Apple command line tools, Python and CMake, run `bash build-mac.sh`. The first build verifies and expands the apartment in `assets/room.zip`. The Windows and macOS builds fetch SDL 2.32.10.

The three editable Blender projects are [Players.blend](tools/heroes/Players.blend), [Fauna.blend](tools/fauna/Fauna.blend) and [JumpScares.blend](tools/horror/JumpScares.blend). The game runs its own C++17, SDL2 and OpenGL engine. It loads the baked apartment supplied with the game. The separate apartment authoring project is outside this distribution.

See [contributing](CONTRIBUTING.md), [credits and license notices](NOTICES.md), [the test workflow](.github/workflows/platforms.yml) and the [issue tracker](https://github.com/LeEz1219/HouseRunner/issues). Demo 3.9's [original Linux manual](DEMO-HISTORY.md), [engineering notes](DEVELOPMENT.md) and [Director data](docs/lab39/validation.md) are retained for reproducibility.
