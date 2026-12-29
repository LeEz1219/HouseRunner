# HouseRunner v0.9.0 · Build the game

Both games produce a `HouseRunner` executable. To choose the right build instructions, look for [UE5/HouseRunner.uproject](UE5/HouseRunner.uproject) for the Unreal game and [CMakeLists.txt](CMakeLists.txt) at the repository root for the SDL2 game.

| Project | Ubuntu | Windows | Apple silicon |
|---|---|---|---|
| v0.9.0 · [Unreal Engine 5.9.0](UE5/HouseRunner.uproject) | [Linux port source](#ubuntu-and-macos-with-unreal-engine) | [Play](#play-the-windows-build) · [Compile](#build-the-editor-and-the-game) · [Cook and stage](#cook-and-stage-the-apartment) · [Checks](#check-the-windows-copy) | [Mac port source](#ubuntu-and-macos-with-unreal-engine) |
| v0.2.0 · [CMake, SDL2 and OpenGL](#build-the-game-with-cmake) | [Ubuntu](#ubuntu) | [Windows](#windows) | [Apple silicon](#apple-silicon) |

The published **v0.9.0** game is a Windows x64 **Development** build. The Ubuntu and macOS port source is available for native build attempts. Its gameplay code passes the [standalone tests](UE5/VERIFICATION.md#ubuntu-and-macos-checks) on Ubuntu x86-64 and Apple silicon. Neither port has a verified Unreal build, packaged launch or play test. The CMake recipes and results apply to **v0.2.0**.

## Play the Windows build

If you want to play **HouseRunner v0.9.0**, get **HouseRunner-v0.9.0-Win64-Development.zip** and its `.sha256` file from the [release](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.9.0). To compile it yourself, go to [Get the project and its assets](#get-the-project-and-its-assets).

1. In PowerShell, open the folder containing both files. Compare the two digests below. If they differ, stop before extracting.

   ```powershell
   $zip = 'HouseRunner-v0.9.0-Win64-Development.zip'
   (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
   Get-Content -LiteralPath "$zip.sha256"
   ```

2. Extract the entire `Windows` folder to a writable location. Check that `Engine` and `HouseRunner` sit beside `HouseRunner.exe`. Keep the second executable under `HouseRunner\Binaries\Win64` where it is. Start the **top-level** executable. [Play-1920x1200.cmd](UE5/Build/Windows/Play-1920x1200.cmd) beside it requests a temporary window size.
3. Check for DX12 and Shader Model 6 support. The archive omits the Unreal prerequisite installer. A fresh profile selects **Balanced**. On a 4 GB card open **Graphics → Detail preset** and select **Performance**. Read the [first run and content warning](02-Game-Guide.md) before playing.

## Get the project and its assets

For a source build use Windows x64, **Unreal Engine 5.9.0**, the Visual Studio C++ game tools and a Windows SDK. The recorded build used MSVC 14.44.35230 and SDK 10.0.26100.0. Allow several GB for the checkout, build products and a separate staged copy. The map and characters are already authored. You can leave Blender closed.

Use Git with Git LFS configured. For a fresh checkout of the release, run these commands in PowerShell from a writable parent folder. If you already have this revision, begin with `git lfs pull` in its root.

```powershell
git clone --branch v0.9.0 --depth 1 https://github.com/LeEz1219/HouseRunner.git HouseRunner-0.9.0
if ($LASTEXITCODE -ne 0) { throw 'Clone failed' }
Set-Location -LiteralPath .\HouseRunner-0.9.0
git lfs pull
if ($LASTEXITCODE -ne 0) { throw 'Asset download failed' }
git lfs fsck
if ($LASTEXITCODE -ne 0) { throw 'Check the LFS objects' }
Get-Item .\UE5\Content\HouseRunner\Apartment.umap, .\UE5\Content\RunnerData\assets\room.d3, .\UE5\Content\RunnerData\assets\fracture.bin |
    Select-Object Name, Length
```

Expect **8,413,207**, **164,130,920** and **1,069,254,460** bytes respectively. A few lines beginning with `version https://git-lfs.github.com/spec/v1` describe a missing asset. Check the [LFS rules](.gitattributes) and restore the objects before opening the project. The root CMake build extracts its own survey from `assets/room.zip`. That step leaves the Unreal map and fracture data unresolved.

## Build the editor and the game

Close the editor. Stay in the repository root and set `$engine` to the **Engine** folder in your installation. Keep this PowerShell window open for staging.

```powershell
$engine = 'D:\unreal\UE_5.9\Engine'
$project = (Resolve-Path -LiteralPath .\UE5\HouseRunner.uproject).Path
$build = Join-Path $engine 'Build\BatchFiles\Build.bat'
foreach ($target in 'HouseRunnerEditor', 'HouseRunner') {
    & $build $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE -ne 0) { throw "$target build failed" }
}
```

The [editor target](UE5/Source/HouseRunnerEditor.Target.cs) includes the authoring module. The [game target](UE5/Source/HouseRunner.Target.cs) builds the client that you will stage. To inspect the level, open [HouseRunner.uproject](UE5/HouseRunner.uproject). The [startup map](UE5/Config/DefaultEngine.ini) is `/Game/HouseRunner/Apartment`. In Play in Editor click the viewport, press **P** to pause and use **Shift+F1** to release the pointer. To try a separate game window with editor binaries and leave the usual profile alone, run

```powershell
& "$engine\Binaries\Win64\UnrealEditor.exe" $project -game -windowed -ResX=1280 -ResY=720 -RunnerTestProfile
```

## Cook and stage the apartment

Close the editor and game. Choose a **new** staging folder. A profile or a log in an old stage can be lost when you reuse it. The skip options depend on both successful builds above.

```powershell
$stage = Join-Path (Split-Path $project) 'Saved\Release-0.9.0'
if (Test-Path -LiteralPath $stage) { throw 'Choose a new stage' }
& "$engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -skipbuildeditor -nocompileeditor -skipbuild -unattended -utf8output -cook -stage -pak -map=/Game/HouseRunner/Apartment "-stagingdirectory=$stage"
if ($LASTEXITCODE -ne 0) { throw 'Cook or stage failed' }
Copy-Item -LiteralPath .\UE5\Build\Windows\Play-1920x1200.cmd -Destination "$stage\Windows" -ErrorAction Stop
(Get-ChildItem -LiteralPath "$stage\Windows\HouseRunner\Content\RunnerData" -File -Recurse).Count
```

The [packaging settings](UE5/Config/DefaultGame.ini) give the cook and the file copier different jobs. Keep the `.pak`, `.utoc` and `.ucas` files together under `HouseRunner\Content\Paks`. Beside that folder expect **208 loose files** under `RunnerData`, including the notices. The [file reader](UE5/Source/HouseRunner/Private/Game/RunnerFiles.cpp) opens the banks directly. A successful cook can still leave you with an incomplete copy if you move only the containers.

## Check the Windows copy

Keep a clean stage. On a disposable copy, follow the [two PowerShell checks](UE5/VERIFICATION.md#repeat-the-checks). Set `$stage` to the directory containing the copied `Windows` folder. The checks use the inner Win64 client. Check the exit code, errors and the end of each log.

| Check | What to look for | If it fails |
|---|---|---|
| `-RunnerChecks -RunnerDay -nullrhi` | `PASS RunnerChecks` and `PASS RunnerDay: 72000` | Check the reported test stage, the absolute content path and the loose banks. This run skips rendering. |
| `-RunnerTour -RunnerBedTest -RenderOffScreen` | 20 of 20 surfaces, 72 routes, 20 supported drops, zero failures and `PASS RunnerBedTest` | Keep the graphics device available. Check the level, query surfaces and [bed test](UE5/Source/HouseRunner/Private/Game/RunnerBedChecks.cpp). |

Both release checks used `-nosound`. Test the launcher, audio and prerequisites separately on the intended machine. Keep debug symbols separately and exclude personal saves, logs, captures and crash reports from a distribution. See the [verification limits](UE5/VERIFICATION.md) before drawing conclusions about other hardware, a clean install or Shipping. The v0.9.0 release provides no validated Ubuntu or macOS UE build.

[Overview](README.md) · [Windows build notes](UE5/README.md) · [Quick player guide](UE5/PLAYER_GUIDE.md) · [Development notes](DEVELOPMENT.md)

## Ubuntu and macOS with Unreal Engine

Start with the [native build instructions](UE5/README.md#ubuntu-and-macos-builds) and [checks for both hosts](UE5/VERIFICATION.md#ubuntu-and-macos-checks). Use a current checkout. The `v0.9.0` tag used in the Windows recipe predates these files. From the repository root look for [UE5/Tools/native_port.py](UE5/Tools/native_port.py). Keep the Windows stage and your local saves separate.

| Native host | Target | Tools for the build and graphics checks |
|---|---|---|
| Ubuntu x86-64 | `Linux` | UE 5.9.0 for Linux, its matching Linux toolchain and a Vulkan SM6 driver and device |
| macOS on Apple silicon | `Mac` | UE 5.9.0 for arm64, compatible Xcode and Metal tools, and Metal SM6 graphics |

Test the gameplay code first. This needs a C++20 compiler and the Git LFS data, and takes a few minutes without Unreal. The `REPLAY` line should match the [recorded one](UE5/VERIFICATION.md#one-replay-on-every-host).

```sh
python3 UE5/Tools/portable_checks.py --day
```

Use a native filesystem and a fresh destination. Set `UE_ENGINE` to your installation's **Engine** directory. With Git LFS data present, use the [build helper](UE5/Tools/native_port.py) to check the release assets and print the proposed commands. On Apple silicon set `target=Mac` in the first line.

```sh
target=Linux
work=$(mktemp -d "$HOME/HouseRunner-0.9.0-XXXXXX") &&
stage="$work/stage" &&
python3 UE5/Tools/native_port.py preflight &&
python3 UE5/Tools/native_port.py plan "$target" --engine "$UE_ENGINE" --stage "$stage"
```

Check the host, toolchain paths, `HouseRunnerEditor` and `HouseRunner` targets and Apartment map. The plan prints commands. To attempt a native Development build after preflight succeeds, run the next commands in order. Stop at the first failure.

```sh
python3 UE5/Tools/native_port.py build "$target" --engine "$UE_ENGINE" --stage "$stage" &&
python3 UE5/Tools/native_port.py verify "$target" --stage "$stage" &&
python3 UE5/Tools/native_port.py smoke "$target" --stage "$stage"
```

On Linux check `Linux/HouseRunner.sh`, its executable bit and the accompanying libraries. On Mac check the arm64 executable, signature and `Contents/UE/HouseRunner/Content` inside `Mac/HouseRunner.app`. Keep the engine files, cooked containers, notices and loose data together. A layout check reads files. The smoke command needs a runnable client. On a graphics host add `--render` to the smoke command to include the live pawn and bed checks. Sound stays off. Check the normal launcher, input, sound, profile persistence and both modes separately.

The [Apple silicon run](https://github.com/LeEz1219/HouseRunner/actions/runs/52460915200) passed the standalone tests and the ranked day with the release data. Its Unreal package job was skipped because no Mac with UE is connected. See [development notes](DEVELOPMENT.md#ubuntu-and-macos-port-checks) for what each check can establish.

## Build the game with CMake

For **HouseRunner v0.2.0** use the root CMake project with **SDL2 and OpenGL**. [Get the original v0.2.0 source at 63967d6](https://github.com/LeEz1219/HouseRunner/archive/63967d6ba851093dbf852bfa38d20bf91465636b.zip), extract the entire folder and follow the instructions for your computer. Use the root `CMakeLists.txt` for this game. The [last pre-rebuild snapshot at 7942fcd](https://github.com/LeEz1219/HouseRunner/archive/7942fcd143b1b29816bb226189a2570ae856499e.zip) also contains the subsequent fixes and the full suite described under [Checks for maintainers](#checks-for-maintainers).

[Ubuntu](#ubuntu) · [Windows](#windows) · [Apple silicon](#apple-silicon) · [Test your copy](#test-your-copy) · [Troubleshooting](#troubleshooting) · [Checks for maintainers](#checks-for-maintainers)

| Computer | Start after building | Tools |
|---|---|---|
| Ubuntu PC, 64-bit Intel or AMD | `./Build/Ubuntu/HouseRunner` | CMake and G++ |
| Windows 10 or 11, 64-bit Intel or AMD | `Build/Windows/HouseRunner.exe` | MSYS2 UCRT64, Ninja, CMake and G++ |
| Mac with an M-series chip | `Build/Apple/HouseRunner.app` | Apple command line tools and CMake |

The [platform tests](RELEASE.md) use Ubuntu 24.04, Windows x64 and Apple silicon. The Mac build sets a macOS 12 deployment target.

## Before you start

1. **Check your computer.** On Ubuntu, open Terminal and run `uname -m`. Look for `x86_64`. On Windows, open **Settings → System → About** and check System type. On macOS, open **Apple menu → About This Mac** and look for an Apple M chip.
2. **Pick a writable local folder.** Use Downloads or a folder you own. Allow a few gigabytes for compilers, downloads and working copies. Avoid building directly inside an archive viewer, a cloud-only folder, an external read-only drive or Program Files.
3. **Get the code.** For v0.2.0 use one of the two fixed revisions above. The [current project ZIP](https://github.com/LeEz1219/HouseRunner/archive/refs/heads/main.zip) and the Git example below track the moving `main` branch and include the UE5 directory too. Extract your chosen archive and open the folder that actually contains `CMakeLists.txt`, `Build`, `assets`, `src` and `tools`. There can be two nested folders with similar names. You can also clone the repository if Git is already installed.

```sh
git clone --depth 1 --branch main https://github.com/LeEz1219/HouseRunner.git HouseRunner
cd HouseRunner
```

4. **Check for a real apartment.** The source ZIP contains the large `assets/room.zip`. The build extracts `room.d3`, checks its SHA-256 digest and places it in `assets`. Keep all other assets and both font licenses in place.
5. **Allow internet access during setup.** Ubuntu downloads system packages. Windows and macOS fetch [SDL 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) and check the archive hash. Once built, you can play offline. No Blender, Unreal Engine, GitHub account or paid developer membership is required to build the game locally.

The desktop graphics driver must provide OpenGL 3.3 core on Ubuntu or Windows. On macOS the game requests OpenGL 4.1 core. A remote desktop or virtual machine may provide fewer features than your physical graphics card.

## How the CMake commands work

Run the commands in the folder **containing** `Build`. Keep that folder open in your terminal. Use CMake 3.20 or later and Python 3.8 or later. You can leave the developer tools closed while playing.

| Command | What it does | What success looks like |
|---|---|---|
| `cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release` | Reads [CMakeLists.txt](CMakeLists.txt) here and prepares a fast build in a separate folder. Substitute the platform commands below. | “Build files have been written to” followed by the destination |
| `cmake --build Build/Ubuntu --parallel 4` | Checks the room, compiles the game and prepares its data. Four compiler jobs can run together. | The terminal returns without an error and the game file appears. |
| `ctest --test-dir Build/Ubuntu -R smoke --output-on-failure` | Starts two short simulated runs without opening a window. | `100% tests passed` |

Repeat the build command after editing the game. Repeat **both** configure and build after updating a checkout or changing compilers. For a clean start, close the game and rename only the generated subfolder for your system, for example `Build/Windows` to `Build/Windows-old`. Keep the parent `Build` directory. It contains the shared build tools. On Windows or macOS, use the exact capitalization shown.

## Ubuntu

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

**Automated graphics check.** Close your game and run the command for your platform from the folder used to build it. The test renders many hidden frames. Leave it running until the prompt returns. It checks movement, lighting, menu navigation, character rigs, attacks, flight, creatures and survival. It deliberately skips live audio and does not save player preferences.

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
| “No such file” or missing CMakeLists.txt | Run `pwd` and `ls`. Open the folder that contains the source files. |
| CMake cannot find the compiler or Ninja | Use the UCRT64 prompt on Windows and check `which cmake g++ ninja`. On Mac check `xcode-select -p`. On Ubuntu check `g++ --version`. Start with a fresh platform subfolder after correcting the tools. |
| CMake reports another source directory or generator | Close the game, rename the generated platform subfolder, and rerun the matching configure command. |
| Missing `room.d3` | From the source root, run `python3 Build/unpack_room.py` or `python Build/unpack_room.py` in UCRT64. |
| Checksum mismatch | Re-extract the source in a clean folder and run the build again. Keep the checksum checks enabled. An edited mesh requires a matching navigation bake. |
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

Run the 22 gameplay regression checks alone with `LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy ctest --test-dir Build/Ubuntu -R '^review$' --output-on-failure`. They use the apartment, temporary profiles and an offscreen SDL window. The full Ubuntu configuration at `7942fcd` has 39 CTest entries. The original `63967d6` predates the platform, capture and standalone world tests.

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

If a check still fails, [open an issue](https://github.com/LeEz1219/HouseRunner/issues) with your OS, graphics device, version, command and first error message. Remove your username and private paths from logs. Include whether Exploration opens and whether the simulation-only check succeeds.
