# HouseRunner v0.9.0 · UE5 build and staging

[Overview](../README.md) · [Player guide](PLAYER_GUIDE.md) · [Release notes](../RELEASE.md) · [Verification](VERIFICATION.md)

Build **Win64 Development** from [HouseRunner.uproject](HouseRunner.uproject) with Unreal Engine **5.9.0**. For Ubuntu x86-64 and Apple silicon, see [Ubuntu and macOS builds](#ubuntu-and-macos-builds) and the [verification record](VERIFICATION.md#ubuntu-and-macos-checks). The gameplay code passes the same tests on both. The Unreal builds still need native validation. The root CMake project builds the v0.2.0 SDL/OpenGL game.

![The sectional below the pin-up art with Garnet on the cushion and Pearl on the chaise](../docs/ue5/living.png)

*UE 5.9.0 editor, Apartment, 1280 × 800. This view uses a smaller shadow cache and wider probe spacing on a 4 GB GPU. It shows the saved map, without the game's High preset or live character camera.*

## Before you build

The following steps cover the Windows Development build.

* Use Windows x64, a DX12 / Shader Model 6 capable GPU, UE 5.9.0, the Visual Studio C++ game toolchain and a Windows SDK. The local build used MSVC 14.44.35230 and Windows SDK 10.0.26100.0. Allow space for several GB of source assets, intermediates and a separate staged copy.
* Use a Git checkout with Git LFS configured. From the repository root run `git lfs pull` and `git lfs fsck`. Confirm that the map and assets contain binary data. `UE5/Content/RunnerData/assets/fracture.bin` must be 1,069,254,460 bytes and `room.d3` 164,130,920 bytes for this revision. A source archive containing LFS pointers will not work.
* The authored apartment, rigs, materials and compiled data are included. No Blender export or regeneration is needed to build. Preserve local maps and profiles before any authoring or staging work.

## Compile and open the map

Run in PowerShell at the repository root. Set `$engine` to the installed engine's `Engine` directory. Keep the editor closed during compilation.

```powershell
$engine = 'D:\unreal\UE_5.9\Engine'
$project = (Resolve-Path '.\UE5\HouseRunner.uproject').Path
$build = Join-Path $engine 'Build\BatchFiles\Build.bat'
foreach ($target in 'HouseRunnerEditor', 'HouseRunner') {
    & $build $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE -ne 0) { throw "$target build failed" }
}
```

Open the project with UE 5.9.0. The editor and game start on `/Game/HouseRunner/Apartment`. Choose Play in Editor, click the viewport to take focus and use **P** to pause. **Shift+F1** frees the pointer. For an isolated window with editor binaries, run the following command after compiling.

```powershell
& "$engine\Binaries\Win64\UnrealEditor.exe" $project -game -windowed -ResX=1280 -ResY=720 -RunnerTestProfile
```

## Cook and stage

Use a new staging directory. Staging can replace files in the target, including any local profile left inside a previous package. In the same PowerShell session, with the editor closed, run

```powershell
$stage = Join-Path (Split-Path $project) 'Saved\Release-0.9.0'
if (Test-Path -LiteralPath $stage) { throw 'Choose a fresh staging directory' }
& "$engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -skipbuildeditor -nocompileeditor -skipbuild -unattended -utf8output -cook -stage -pak -map=/Game/HouseRunner/Apartment "-stagingdirectory=$stage"
if ($LASTEXITCODE -ne 0) { throw 'Windows cook or stage failed' }
Copy-Item '.\UE5\Build\Windows\Play-1920x1200.cmd' "$stage\Windows"
```

Ship the entire cleaned `Windows` tree together. Keep the top-level launcher, `Engine`, the inner Win64 executable and DLLs, all `.pak`, `.utoc` and `.ucas` containers, the 208 loose `HouseRunner/Content/RunnerData` files and notices. Keep debug symbols separately. Exclude personal profiles, logs, test screenshots and crash reports. The configuration skips the prerequisites installer. Check prerequisites on a clean Windows machine before distributing.

Start `Windows\HouseRunner.exe` or use [Play-1920x1200.cmd](Build/Windows/Play-1920x1200.cmd) beside it to request a temporary 1920 × 1200 window. Use a copy for [package checks](VERIFICATION.md). Packaging and testing a Development build does not validate Shipping, code signing or an installer.

## Ubuntu and macOS builds

**Experimental. Neither native package has been verified.** The gameplay code compiles and passes its simulation tests on Ubuntu x86-64 and Apple silicon, with [the same replay on both](VERIFICATION.md#one-replay-on-every-host). No Unreal build, cook or rendered frame has been made on either system. These targets share the [UE 5.9.0 project](HouseRunner.uproject), Development configuration, Apartment map, 120 Hz gameplay, characters, audio and version 6 profiles from the Windows game. The [CMake instructions](../06-Build-TheGame-.md) cover v0.2.0.

The ports build on the published `v0.9.0` commit `f7343d91a2f54a6abeadca94162516f3f91f84a9`. The original Windows source at `ca2c7743701f41bc9a63bb77593a5106434d32bb` has [the same project and assets](https://github.com/LeEz1219/HouseRunner/compare/ca2c7743701f41bc9a63bb77593a5106434d32bb...f7343d91a2f54a6abeadca94162516f3f91f84a9). Use a checkout containing the port changes. Keep the verified Windows checkout, staged files, player saves and distribution ZIP separate.

| First target | Required for native testing | What to inspect |
| --- | --- | --- |
| Ubuntu x86-64 | Native UE 5.9.0 editor, Linux toolchain matching the engine's `Linux_SDK.json` (v26 Clang 20.1.8 here), Vulkan SM6 GPU and driver for graphics. [Epic lists](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine) NVIDIA 570 or later, or AMD RADV 24.2.8 or later, and recommends Ubuntu 22.04. | Exact path casing, launch permissions, mouse capture and Vulkan rendering |
| macOS arm64 | Native Apple silicon UE 5.9.0 editor, compatible Xcode and Metal tools, Metal SM6 hardware for graphics | Bundle paths, local signature, Retina scaling, modifier keys and mouse capture |

Use a non-root account and a separate source tree on the native filesystem. Have Python 3.9+, Git LFS and the required build tools available first. The helpers do not install an engine or SDK. Close the editor during builds. Leave space for a full cook, stage and disposable test copy.

The [target settings](Config/DefaultEngine.ini) keep Nanite, virtual shadow maps and software Lumen. The [Linux](Config/Linux/LinuxEngine.ini) and [Mac](Config/Mac/MacEngine.ini) overrides select standard sorted transparency. Check layered glass, posters, fabrics and HUD composition against Windows. The Windows DX12 settings remain in place. The presets read [graphics memory](VERIFICATION.md#graphics-memory-on-each-system) differently on each system. The Mac bundle ID is provisional and signing is for local execution only. Intel Macs, Linux arm64, SM5 fallbacks, Shipping and notarization are outside these checks.

### Cook and stage on the native host

Run the [asset and compiler checks](VERIFICATION.md#standalone-checks) from the repository root first. Set `UE_ENGINE` to the installed engine's **Engine** directory. Choose one target, `Linux` on Ubuntu or `Mac` on macOS. The examples use a fresh destination. The [helper](Tools/native_port.py) refuses an existing build destination. The `plan` command only prints the editor, game and BuildCookRun commands and works on other hosts.

```sh
target=Linux   # On Apple silicon use target=Mac
stage="$(mktemp -d "$HOME/HouseRunner-0.9.0-XXXXXX")/stage"
python3 UE5/Tools/native_port.py plan "$target" --engine "$UE_ENGINE" --stage "$stage"
python3 UE5/Tools/native_port.py build "$target" --engine "$UE_ENGINE" --stage "$stage"
```

Build compiles both targets, cooks `/Game/HouseRunner/Apartment`, stages Pak and IoStore containers, and verifies the result. Repeat just the layout check with `verify "$target" --stage "$stage"`. Keep the whole Linux tree including `Linux/HouseRunner.sh`, the x86-64 executable and Engine libraries. On Mac verify the arm64 executable and signature of `Mac/HouseRunner.app`. The expected Mac game content is inside `Contents/UE/HouseRunner/Content`. Preserve executable modes, symlinks, containers, notices and loose `RunnerData`. Never copy Windows cooked files into these packages.

Run the [packaged client checks](VERIFICATION.md#packaged-client-checks) against this stage before attempting an interactive session.

## Working on the project

The runtime module lives in [Source/HouseRunner](Source/HouseRunner). [HouseRunnerAuthor](Source/HouseRunnerAuthor) is editor-only. The dedicated Android file-server plugin is disabled. Keep generated credentials, `Saved`, `Intermediate`, `Binaries`, caches, test evidence and local checkpoints outside source control.

[Materials and posters](ArtDirection.md) · [Character assets](Characters.md) · [Blender source recovery](BlendSources.md) · [Collision, fracture and repair](Physics.md)
