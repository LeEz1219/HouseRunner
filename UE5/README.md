# HouseRunner v0.9.0 · UE5 Rebuild for Windows

[Overview](../README.md) · [Player guide](PLAYER_GUIDE.md) · [Release notes](../RELEASE.md) · [Verification](VERIFICATION.md)

Build **Win64 Development** from [HouseRunner.uproject](HouseRunner.uproject) with Unreal Engine **5.9.0**. For Ubuntu x86-64 and Apple silicon, use the [native port guide](NATIVE_PORTS.md) and check the [verification record](VERIFICATION.md#ubuntu-and-macos-checks) first. Both ports still need native validation. The root CMake project builds the older SDL/OpenGL game.

![The sectional below the pin-up art with Garnet on the cushion and Pearl on the chaise](../docs/ue5/living.png)

*UE 5.9.0 editor, Apartment, 1280 × 800. This view uses a smaller shadow cache and wider probe spacing on a 4 GB GPU. It shows the saved map, without the game's High preset or live character camera.*

## Before you build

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

## Working on the project

The runtime module lives in [Source/HouseRunner](Source/HouseRunner). [HouseRunnerAuthor](Source/HouseRunnerAuthor) is editor-only. The dedicated Android file-server plugin is disabled. Keep generated credentials, `Saved`, `Intermediate`, `Binaries`, caches, test evidence and local checkpoints outside source control.

[Materials and posters](ArtDirection.md) · [Character assets](Characters.md) · [Blender source recovery](BlendSources.md) · [Collision, fracture and repair](Physics.md)
