# HouseRunnerV0.2.0 · Build the game with CMake

For **v0.2.0**, download the [current source ZIP](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip) and follow the compile instructions for your computer. For the earlier [v0.1.0 player downloads](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.1.0), choose the ZIP for your operating system and **extract the entire folder**. The game needs its art, sounds and shaders on disk.

[Ubuntu](#ubuntu) · [Windows](#windows) · [Apple silicon](#apple-silicon) · [Test your copy](#test-your-copy) · [Troubleshooting](#troubleshooting) · [Checks for maintainers](#checks-for-maintainers)

| Computer | v0.1.0 player download | What to open | Source build |
|---|---|---|---|
| Ubuntu PC, 64-bit Intel or AMD | HouseRunnerV0.1.0-Ubuntu-x86_64.zip | HouseRunner | CMake and G++ |
| Windows 10 or 11, 64-bit Intel or AMD | HouseRunnerV0.1.0-Windows-x64.zip | HouseRunner.exe | MSYS2 UCRT64, Ninja, CMake and G++ |
| Mac with an M-series chip | HouseRunnerV0.1.0-macOS-arm64.zip | HouseRunner.app | Apple command line tools and CMake |

The Ubuntu binary targets 24.04. An older system may need a local build with a recent C++17 compiler. The Mac build sets a macOS 12 deployment target. See [release checks](RELEASE.md) for the actual test systems and limits. Windows on ARM, Intel Macs, tablets and phones are outside these builds.

## Before you start

1. **Check your computer.** On Ubuntu, open Terminal and run `uname -m`. Look for `x86_64`. On Windows, open **Settings → System → About** and check System type. On macOS, open **Apple menu → About This Mac** and look for an Apple M chip.
2. **Pick a writable local folder.** Use Downloads or a folder you own. Allow a few gigabytes for compilers, downloads and working copies. Avoid building directly inside an archive viewer, a cloud-only folder, an external read-only drive or Program Files.
3. **Get the code.** Download [the current project ZIP](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip). Extract it and open the folder that actually contains `CMakeLists.txt`, `Build`, `assets`, `src` and `tools`. There can be two nested folders with similar names. You can also clone the repository if Git is already installed.

```sh
git clone --depth 1 --branch main https://github.com/LeEz1219/HouseRunner.git HouseRunner
cd HouseRunner
```

4. **Check for a real apartment.** The source ZIP contains the large `assets/room.zip`. The build extracts `room.d3`, checks its SHA-256 digest and places it in `assets`. The playable ZIP already has the expanded mesh. Keep all other assets and both font licenses in place.
5. **Allow internet access during setup.** Ubuntu downloads system packages. Windows and macOS fetch [SDL 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) and check the archive hash. Once built, you can play offline. No Blender, Unreal Engine, GitHub account or paid developer membership is required to build the game locally.

The desktop graphics driver must provide OpenGL 3.3 core on Ubuntu or Windows. On macOS the game requests OpenGL 4.1 core. A remote desktop or virtual machine may provide fewer features than your physical graphics card.

## How the CMake commands work

These instructions match the [main branch](https://github.com/LeEz1219/HouseRunner). A source snapshot attached to the original release uses a different layout. If you cannot find `CMakeLists.txt` next to `Build`, download the current project ZIP above. Your existing player download still works.

Run the commands in the folder **containing** `Build`. Keep that folder open in your terminal. Use CMake 3.20 or later and Python 3.8 or later. You can leave the developer tools closed while playing.

| Command | What it does | What success looks like |
|---|---|---|
| `cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release` | Reads [CMakeLists.txt](CMakeLists.txt) here and prepares a fast build in a separate folder. Substitute the platform commands below. | “Build files have been written to” followed by the destination |
| `cmake --build Build/Ubuntu --parallel 4` | Checks the room, compiles the game and prepares its data. Four compiler jobs can run together. | The terminal returns without an error and the game file appears. |
| `ctest --test-dir Build/Ubuntu -R smoke --output-on-failure` | Starts two short simulated runs without opening a window. | `100% tests passed` |

Repeat the build command after editing the game. Repeat **both** configure and build after updating a checkout or changing compilers. For a clean start, close the game and rename only the generated subfolder for your system, for example `Build/Windows` to `Build/Windows-old`. Keep the parent `Build` directory. It contains the shared build tools. On Windows or macOS, use the exact capitalization shown.

## Ubuntu

### Play the ZIP

1. Extract the Ubuntu ZIP, open the folder and right-click a blank area. Choose **Open in Terminal**.
2. Install the runtime libraries if needed. Ubuntu asks for your login password when using `sudo`. Characters stay invisible while you type.

```sh
sudo apt update
sudo apt install libsdl2-2.0-0 libgl1
chmod +x HouseRunner
./HouseRunner
```

3. For future launches, open the executable from Files or repeat the last command. If your file manager asks, choose **Run**.

### Compile the source

1. In the source folder, open Terminal. Type `ls CMakeLists.txt Build` to confirm you are in the right place.
2. Install the compiler, CMake and the libraries. Copy one line at a time.

```sh
sudo apt update
sudo apt install build-essential cmake python3 libsdl2-2.0-0 libgl1
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Ubuntu --parallel 4
ctest --test-dir Build/Ubuntu -R smoke --output-on-failure
./Build/Ubuntu/HouseRunner --help
./Build/Ubuntu/HouseRunner
```

3. The help command prints the version and options, then exits. The last line opens the game. To rebuild and start in one step next time, use `sh Build/run.sh`. The launcher forwards options, for example `sh Build/run.sh --windowed --size 960x540`.
4. Ubuntu links the original data folders into `Build/Ubuntu`. Keep the source folder intact. For a copy you can move, use `python3 Build/package_game.py Ubuntu-x86_64` and take the ZIP from `Build/dist`.

On a hybrid laptop try `./Build/Ubuntu/HouseRunner --gpu system --windowed --size 960x540` if a selected GPU will not open. The GPU selection and restart controls are Linux features. Try `--quality performance` for a slower computer.

## Windows

### Play the ZIP

1. In File Explorer, right-click the Windows ZIP and choose **Extract All**. Open the folder containing the new **HouseRunner.exe**. Explorer may hide the `.exe` ending.
2. Check that the adjacent folders include **assets**, **fonts** and **shaders**. Double-click **HouseRunner.exe**. It is a desktop program and launches without a console.
3. This executable has no publisher signature. If Windows blocks the download, verify the source and checksum or follow the local build below. Do not turn off system protection or download individual driver DLLs from third-party download sites.

### Compile the source

1. For the exact example below, rename the extracted folder containing `CMakeLists.txt` to **HouseRunner** and place it in **Downloads**. Keep the original ZIP elsewhere.
2. Install [MSYS2 from its official installer](https://www.msys2.org/). Leave its default folder in place. Launch **MSYS2 UCRT64** from Start. The prompt should contain **UCRT64**. These commands use that terminal.
3. Update the tools with `pacman -Syu`. Type **Y** when prompted. If the terminal asks to close, let it finish, reopen **MSYS2 UCRT64** and run the same update again.
4. Install the 64-bit compiler, resource tools, Python, CMake and Ninja. Ninja runs the compile steps CMake prepares.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

5. Open the source folder in UCRT64. Type `cd ` with a space, drag the folder from Explorer into the terminal and press Enter. If you used the name and location in step 1, you can use the first line below instead. Check that `echo "$MSYSTEM"` says `UCRT64`.

```sh
cd "$(cygpath -u "$USERPROFILE")/Downloads/HouseRunner"
ls CMakeLists.txt Build
cmake -S . -B Build/Windows -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Windows --parallel 4
ctest --test-dir Build/Windows -R smoke --output-on-failure
./Build/Windows/HouseRunner.exe
```

6. The compiler embeds the SDL2 and compiler libraries in the game. The first build copies the data next to the EXE. Keep **assets**, **fonts** and **shaders** together with it. You can launch **Build → Windows → HouseRunner.exe** directly in Explorer later.
7. For a portable copy, run `python Build/package_game.py Windows-x64` from the project root in UCRT64. Find the ZIP in **Build → dist**.

Windows chooses the GPU. For a laptop, try **Settings → System → Display → Graphics**, add the game executable and choose a GPU. If the program reports a missing OpenGL feature, install the driver provided for your graphics hardware.

## Apple silicon

### Play the ZIP

1. Double-click the macOS ZIP in Finder. Open the extracted folder and move **HouseRunner.app** into Applications or a folder you own. The data is inside the application.
2. Double-click the app. It has a local ad hoc signature. There is no Apple Developer ID signature or notarization. If macOS blocks it, use the local source build below. Leave Gatekeeper enabled.
3. To play on a trackpad, open **Controls & audio** first. Assign **Class trait** to a spare key. **Q** and **Z** provide keyboard attacks. Some Mac keyboards need **Fn** or the globe key held while pressing a function key.

### Compile the source

1. Open **Applications → Utilities → Terminal**. Run `uname -m`. It must print `arm64`. If the Mac has an M chip but the command prints `x86_64`, open a native terminal with **Open using Rosetta** disabled in Terminal's Get Info window.
2. Run the command below. Accept the installation prompt and wait for the [Apple command line tools](https://developer.apple.com/xcode/resources/) to finish. If already installed, continue.

```sh
xcode-select --install
```

3. Check `clang++ --version`, `python3 --version` and `cmake --version`. Use Python 3.8 or later and CMake 3.20 or later. If needed install [Python for macOS](https://www.python.org/downloads/macos/) and the [CMake macOS application](https://cmake.org/download/). Drag CMake to Applications, then make its commands visible in this terminal with `export PATH="/Applications/CMake.app/Contents/bin:$PATH"`. If you already use Homebrew, `brew install cmake python` is another option.
4. Type `cd ` with a trailing space, drag your extracted source folder into Terminal, and press Return. Run the following commands.

```sh
ls CMakeLists.txt Build
cmake -S . -B Build/Apple -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build Build/Apple --parallel 4
ctest --test-dir Build/Apple -R smoke --output-on-failure
open Build/Apple/HouseRunner.app
```

5. The first build compiles SDL, puts art, shaders, fonts and the SDL notice into the app, signs the finished bundle locally and checks the signature and architecture. In Finder, open **Build → Apple** and drag **HouseRunner.app** into Applications if desired.
6. The shortcut `bash Build/build-mac.sh` configures and builds from the same source folder. Run it again after editing code or art. Editing the application contents directly invalidates its signature. For a portable ZIP, use `python3 Build/package_game.py macOS-arm64`. Find the archive in `Build/dist`.

## Test your copy

**Quick visual check.** Lower your volume before playing. Both modes contain sudden close-up creatures, lighting changes and loud sounds. At the title screen change hero with the arrows. Open Exploration, walk with **WASD**, jump with **Space**, switch characters with **C**, then open **M** and select a destination. Press **Esc** to pause. Return to the title and open Survival. Select Easy and check the health and clock displays. Move, attack, pause, then quit. Change one volume slider and relaunch to check that preferences persist. See the [player guide](02-Game-Guide.md) for more controls.

**Automated graphics check.** Close your game and run the command for your platform from the folder used to build it. For an extracted player ZIP on Ubuntu or Windows, replace `./Build/Ubuntu/` or `./Build/Windows/` with `./`. The test renders many hidden frames. Leave it running until the prompt returns. It checks movement, lighting, menu navigation, character rigs, attacks, flight, creatures and survival. It deliberately skips live audio and does not save player preferences.

| System | Command |
|---|---|
| Ubuntu Terminal | `./Build/Ubuntu/HouseRunner --test --size 640x360` |
| Windows UCRT64 | `./Build/Windows/HouseRunner.exe --test --size 640x360 > test.txt 2>&1 && echo PASS` |
| Mac Terminal, source folder | `Build/Apple/HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` |
| Mac Terminal, extracted player folder | `HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` |

If the Mac reports **Apple Software Renderer**, the full test can take a long time. For a shorter graphics check from the source folder, run the command below. Open the resulting file in Preview to check that the character, apartment and controls are visible.

```sh
Build/Apple/HouseRunner.app/Contents/MacOS/HouseRunner --play --quality performance --size 640x360 --capture "$PWD/room.ppm"
```

After the full test on Ubuntu or Mac, look for the line beginning **PASS: 9 spawns and jumps**. Immediately run `echo $?` to check for exit code 0. On Windows, the GUI program may not display a log in a terminal. Open PowerShell in the EXE folder to explicitly wait and check the exit code.

```powershell
$process = Start-Process -FilePath .\HouseRunner.exe -ArgumentList '--test','--size','640x360' -Wait -PassThru -RedirectStandardOutput test.txt -RedirectStandardError errors.txt
$process.ExitCode
```

**Simulation only.** To check that the world loads without drawing a window, take the executable path in the table and replace everything after it with `--balance medium --minutes 1 --runs 2 > smoke.csv`. The CSV should have a header and two results. This runs two simulated minutes at most. It provides no evidence about your graphics driver. Windows runs trials sequentially even if you request extra workers.

## Troubleshooting

| Symptom | What to try |
|---|---|
| “No such file” or missing CMakeLists.txt | Run `pwd` and `ls`. Open the folder that contains the source files. A player download has no compiler files. |
| CMake cannot find the compiler or Ninja | Use the UCRT64 prompt on Windows and check `which cmake g++ ninja`. On Mac check `xcode-select -p`. On Ubuntu check `g++ --version`. Start with a fresh platform subfolder after correcting the tools. |
| CMake reports another source directory or generator | Close the game, rename the generated platform subfolder, and rerun the matching configure command. |
| Missing `room.d3` | From the source root, run `python3 Build/unpack_room.py` or `python Build/unpack_room.py` in UCRT64. In a player ZIP extract again into a fresh folder. |
| Checksum mismatch | Download the matching release again. Never skip the checksum or mix files from other versions. An edited mesh requires a matching navigation bake. |
| Compiler killed or system freezes | Close heavy programs. Build again with `--parallel 2` in place of `--parallel 4`. |
| Sound missing | Check the output device and volume before opening the game. Check master mute and the separate effects, scare and music sliders. Hidden tests do not open speakers. |
| Tiny or black window | Run with `--windowed --size 960x540 --quality performance`. Verify the hardware driver and start from a local desktop session. |
| Only the hidden test fails | Ubuntu needs SDL2 with the offscreen video driver and working EGL. On Windows and macOS the hidden window still needs desktop graphics. Try the normal game and the simulation-only check separately. |
| Settings won't stick | Test a normal interactive launch. Check that the profile folder below is writable. Back up the file before resetting anything. |
| New version behaves like an old one | Extract into a new folder and build again. Check the title version. A shortcut or Applications copy can point to an older executable. |

The settings folder is `~/.config/houserunner` on Ubuntu and macOS unless an absolute `XDG_CONFIG_HOME` overrides the base. On Windows paste `%APPDATA%\houserunner` into Explorer. Close the game and copy this folder somewhere safe before testing defaults. Rename its `.conf` file to keep a backup. Restore it with the game closed to recover your records. The game also renames a profile it cannot use to `demo3.conf.bak` at the next save, after copying its records forward. No in-progress apartment is saved.

## Checks for maintainers

For the full Ubuntu suite, enable the extra tests and install the software graphics driver and NumPy. The explicit Python path selects the interpreter that has Ubuntu's NumPy package. The launch test simulates a driver mismatch, so its restart messages are expected.

```sh
sudo apt install python3-numpy libgl1-mesa-dri libegl1
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release -DHR_FULL_TESTS=ON -DPython3_EXECUTABLE=/usr/bin/python3
cmake --build Build/Ubuntu --parallel 4
LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy ctest --test-dir Build/Ubuntu --output-on-failure -j2
python3 Build/package_game.py Ubuntu-x86_64
```

The suite includes smoke, graphics and startup tests, navigation bake verification, AI and combat checks, audio, settings, statistical fixtures and single-worker versus multi-worker comparisons. Use `ctest --test-dir Build/Ubuntu -N` to list them. To run only a few, append `-R 'nav|director|climb'` to the CTest command. CMake remembers the option. Configure again with `-DHR_FULL_TESTS=OFF` for just the game and smoke test.

Run the 22 gameplay regression checks alone with `LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy ctest --test-dir Build/Ubuntu -R '^review$' --output-on-failure`. They use the apartment, temporary profiles and an offscreen SDL window. The full Ubuntu configuration has 36 CTest entries.

CMake supplies the version shown by `--help`, the title and console, Windows resources and the Mac bundle. The packager reads that build’s CMake cache. The v0.2.0 packages use the prefix `HouseRunnerV0.2.0-` followed by `Ubuntu-x86_64`, `Windows-x64` or `macOS-arm64` and `.zip`.

### Optional Windows cross-build on Ubuntu

Use this in a fresh checkout with no native Windows output. Building the EXE on Ubuntu does not test the Windows graphics driver. Extract and test the packaged ZIP on Windows.

```sh
sudo apt install cmake build-essential python3 g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64
cmake -S . -B Build/Windows -DCMAKE_TOOLCHAIN_FILE=Build/mingw64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build Build/Windows --parallel 4
python3 Build/package_game.py Windows-x64
```

The native Mac application needs Apple's SDK on a Mac. See [the platform workflow](.github/workflows/platforms.yml) for exactly which checks run on each host.

For checksum comparison, use `sha256sum filename.zip` on Ubuntu, `shasum -a 256 filename.zip` on macOS or `Get-FileHash .\filename.zip -Algorithm SHA256` in PowerShell. Compare the full 64-digit result to the line for that exact release asset in **SHA256SUMS.txt**. GitHub's automatic source archives can differ from the named **Source** ZIP.

If a check still fails, [open an issue](https://github.com/LeEz1219/HouseRunner/issues) with your OS, graphics device, version, command and first error message. Remove your username and private paths from logs. Include whether Exploration opens and whether the simulation-only check succeeds.
