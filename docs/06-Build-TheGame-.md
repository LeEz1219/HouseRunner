# HouseRunnerV0.1.0 · Build the game at home

You can play without installing a development environment. On the [release page](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.1.0), pick the ZIP with your operating system in its name and **extract the entire folder**. The game needs its art, sounds and shaders on disk. If you want to compile it yourself or test a change, use the **Source** ZIP and follow the instructions for your computer below.

[Ubuntu](#ubuntu) · [Windows](#windows) · [Apple silicon](#apple-silicon) · [Test your copy](#test-your-copy) · [Troubleshooting](#troubleshooting) · [Checks for maintainers](#checks-for-maintainers)

| Computer | Ready-made game | What to open | Source build |
|---|---|---|---|
| Ubuntu PC, 64-bit Intel or AMD | HouseRunnerV0.1.0-Ubuntu-x86_64.zip | HouseRunner | GNU Make and G++ |
| Windows 10 or 11, 64-bit Intel or AMD | HouseRunnerV0.1.0-Windows-x64.zip | HouseRunner.exe | MSYS2 UCRT64 and G++ |
| Mac with an M-series chip | HouseRunnerV0.1.0-macOS-arm64.zip | HouseRunner.app | Apple command line tools and CMake |

The Ubuntu binary targets 24.04. An older system may need a local build with a recent C++17 compiler. The Mac build sets a macOS 12 deployment target. See [release checks](../RELEASE.md) for the actual test systems and limits. Windows on ARM, Intel Macs, tablets and phones are outside these builds.

## Before you start

1. **Check your computer.** On Ubuntu, open Terminal and run `uname -m`. Look for `x86_64`. On Windows, open **Settings → System → About** and check System type. On macOS, open **Apple menu → About This Mac** and look for an Apple M chip.
2. **Pick a writable local folder.** Use Downloads or a folder you own. Allow a few gigabytes for compilers, downloads and working copies. Avoid building directly inside an archive viewer, a cloud-only folder, an external read-only drive or Program Files.
3. **Get the code.** Download [the v0.1.0 source ZIP](https://github.com/LeEz1219/HouseRunner/archive/refs/tags/v0.1.0.zip). Extract it and open the folder that actually contains `Makefile`, `windows.mk`, `build-mac.sh`, `assets`, `src` and `tools`. There can be two nested folders with similar names. You can also clone the release if Git is already installed.

```sh
git clone --depth 1 --branch v0.1.0 https://github.com/LeEz1219/HouseRunner.git HouseRunner
cd HouseRunner
```

4. **Check for a real apartment.** The source ZIP contains the large `assets/room.zip`. The build extracts `room.d3`, checks its SHA-256 digest and places it in `assets`. The playable ZIP already has the expanded mesh. Keep all other assets and both font licenses in place.
5. **Allow internet access during setup.** Ubuntu downloads system packages. Windows and macOS fetch [SDL 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) and check the archive hash. Once built, you can play offline. No Blender, Unreal Engine, GitHub account or paid developer membership is required to build the game locally.

The desktop graphics driver must provide OpenGL 3.3 core on Ubuntu or Windows. On macOS the game requests OpenGL 4.1 core. A remote desktop or virtual machine may provide fewer features than your physical graphics card.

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

1. In the **source** folder, open Terminal as above. Run `ls` and confirm that you see `Makefile`.
2. Install the compiler, Python and game libraries. Copy one line at a time.

```sh
sudo apt update
sudo apt install build-essential python3 libsdl2-2.0-0 libgl1
make -j4
./HouseRunner --help
./HouseRunner
```

3. The compiler prints one command for each file. A working build leaves an executable named **HouseRunner** next to the Makefile. The help command prints the version and settings, then exits. The final line opens the game.
4. You can also use `sh run.sh` in a source checkout. It builds if the program is missing or incompatible. After editing code use `make -j4` to pick up changes. Use `make -j2` on a computer short of memory.

On a hybrid laptop, try `./HouseRunner --gpu system --windowed --size 960x540` if the selected GPU will not open. The in-game GPU selection and restart controls are Linux features. Try `--quality performance` for a slower computer.

## Windows

### Play the ZIP

1. In File Explorer, right-click the Windows ZIP and choose **Extract All**. Open the folder containing the new **HouseRunner.exe**. Explorer may hide the `.exe` ending.
2. Check that the adjacent folders include **assets**, **fonts** and **shaders**. Double-click **HouseRunner.exe**. It is a desktop program and launches without a console.
3. This executable has no publisher signature. If Windows blocks the download, verify the source and checksum or follow the local build below. Do not turn off system protection or download individual driver DLLs from third-party download sites.

### Compile the source

1. For the exact example below, rename the extracted folder containing `windows.mk` to **HouseRunner** and place it in **Downloads**. Keep the original ZIP elsewhere.
2. Install [MSYS2 from its official installer](https://www.msys2.org/). Leave its default folder in place. Launch **MSYS2 UCRT64** from Start. The prompt should contain **UCRT64**. These commands use that terminal.
3. Update the tools with `pacman -Syu`. Type **Y** when prompted. If the terminal asks to close, let it finish, reopen **MSYS2 UCRT64** and run the same update again.
4. Install Make, the 64-bit compiler, its resource tools and Python.

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python
```

5. Open the source folder in the terminal. You can type `cd ` with a space, drag the folder from Explorer into the terminal, then press Enter. For a normal Downloads location these commands also work.

```sh
cd "$(cygpath -u "$USERPROFILE")/Downloads/HouseRunner"
ls windows.mk
make -f windows.mk -j4
./HouseRunner.exe
```

6. When you see the title, exit using the menu. You can now open the EXE from Explorer. The build links the SDL2 and compiler runtimes into the program. You can also start it from PowerShell with `.\HouseRunner.exe --windowed --size 960x540`.
7. To make a portable copy from the completed source build, run `python tools/package_game.py Windows-x64` in UCRT64. Find the ZIP in **dist**.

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
ls build-mac.sh
bash build-mac.sh
open build-mac/HouseRunner.app
```

5. The first build fetches SDL, compiles the game and puts art, shaders, fonts and the SDL notice in the app. It applies and verifies an ad hoc signature and checks for ARM64 code. The final command opens the game. To keep it, copy **HouseRunner.app** from **build-mac** into Applications.
6. Rerun the script after a code or asset change. Editing the application contents directly invalidates its signature. For a portable ZIP use `python3 tools/package_game.py macOS-arm64`.

## Test your copy

**Quick visual check.** Lower your volume before playing. Both modes contain sudden close-up creatures, lighting changes and loud sounds. At the title screen change hero with the arrows. Open Exploration, walk with **WASD**, jump with **Space**, switch characters with **C**, then open **M** and select a destination. Press **Esc** to pause. Return to the title and open Survival. Select Easy and check the health and clock displays. Move, attack, pause, then quit. Change one volume slider and relaunch to check that preferences persist. See the [player guide](02-Game-Guide.md) for more controls.

**Automated graphics check.** Close your game and run the command for your platform from the folder used to build it. On Ubuntu and Windows the command also works in the extracted player folder. The test renders many hidden frames. Leave it running until the prompt returns. It checks movement, lighting, menu navigation, character rigs, attacks, flight, creatures and survival. It deliberately skips live audio and does not save player preferences.

| System | Command |
|---|---|
| Ubuntu Terminal | `./HouseRunner --test --size 640x360` |
| Windows UCRT64 | `./HouseRunner.exe --test --size 640x360 > test.txt 2>&1 && echo PASS` |
| Mac Terminal, source folder | `build-mac/HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` |
| Mac Terminal, extracted player folder | `HouseRunner.app/Contents/MacOS/HouseRunner --test --size 640x360` |

If the Mac reports **Apple Software Renderer**, the full test can take a long time. For a shorter graphics check from the source folder, run the command below. Open the resulting file in Preview to check that the character, apartment and controls are visible.

```sh
build-mac/HouseRunner.app/Contents/MacOS/HouseRunner --play --quality performance --size 640x360 --capture "$PWD/room.ppm"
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
| “No such file” or no Makefile | Run `pwd` and `ls`. Open the folder that contains the source files. A player download has no compiler files. |
| Missing `room.d3` | From the source root, run `python3 tools/unpack_room.py` or `python tools/unpack_room.py` in UCRT64. In a player ZIP extract again into a fresh folder. |
| Checksum mismatch | Download the matching release again. Never skip the checksum or mix files from other versions. An edited mesh requires a matching navigation bake. |
| Compiler killed or system freezes | Close heavy programs. Build again with `-j2` in place of `-j4`. For the Mac script reduce `--parallel 4` to `--parallel 2`. |
| Sound missing | Check the output device and volume before opening the game. Check master mute and the separate effects, scare and music sliders. Hidden tests do not open speakers. |
| Tiny or black window | Run with `--windowed --size 960x540 --quality performance`. Verify the hardware driver and start from a local desktop session. |
| Only the hidden test fails | Ubuntu needs SDL2 with the offscreen video driver and working EGL. On Windows and macOS the hidden window still needs desktop graphics. Try the normal game and the simulation-only check separately. |
| Settings won't stick | Test a normal interactive launch. Check that the profile folder below is writable. Back up the file before resetting anything. |
| New version behaves like an old one | Extract into a new folder and build again. Check the title version. A shortcut or Applications copy can point to an older executable. |

The name `demo3.conf` preserves earlier settings and records. On Ubuntu and macOS it lives under `~/.config/houserunner/` unless an absolute `XDG_CONFIG_HOME` overrides the base. On Windows paste `%APPDATA%\houserunner` into Explorer. With the game closed, rename the file to `demo3.conf.backup` if you want to test defaults. Restore your backup with the game closed to recover your records. No in-progress apartment is saved.

## Checks for maintainers

From a clean Ubuntu source folder use the following commands for the full suite. The extra libraries enable software OpenGL and the asset validator. The launch test simulates a driver mismatch, so its restart messages are expected.

```sh
sudo apt install python3-numpy libgl1-mesa-dri libegl1
make -j4
LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy make -j2 check check-lighting
python3 tools/package_game.py Ubuntu-x86_64
```

For a Windows cross-build on Ubuntu, install `g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 python3 make` and run `make -f windows.mk -j4`. The Windows command is the same as on MSYS2 because the makefile detects the host. Use a fresh folder per toolchain. The source build of the Mac application needs a Mac with Apple's SDK.

For checksum comparison, use `sha256sum filename.zip` on Ubuntu, `shasum -a 256 filename.zip` on macOS or `Get-FileHash .\filename.zip -Algorithm SHA256` in PowerShell. Compare the full 64-digit result to the line for that exact release asset in **SHA256SUMS.txt**. GitHub's automatic source archives can differ from the named **Source** ZIP.

If a check still fails, [open an issue](https://github.com/LeEz1219/HouseRunner/issues) with your OS, graphics device, version, command and first error message. Remove your username and private paths from logs. Include whether Exploration opens and whether the simulation-only check succeeds.
