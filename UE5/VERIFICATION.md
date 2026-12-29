# HouseRunner v0.9.0 · Platform verification

[Build and stage](README.md) · [Player guide](PLAYER_GUIDE.md) · [Release notes](../RELEASE.md)

## Current Windows build

Both [Unreal project settings](Config/DefaultGame.ini) and the [in-game version](Source/HouseRunner/Private/Game/game.hpp) specify **0.9.0**. These checks used Unreal Engine 5.9.0 on Windows 11 x64, Win64 Development, MSVC 14.44.35230 and Windows SDK 10.0.26100.0.

| Check | Recorded outcome |
| --- | --- |
| Editor and game | HouseRunnerEditor and HouseRunner compiled successfully. |
| Cook and stage | BuildCookRun cooked the Apartment map and staged the Windows package. AutomationTool returned 0. |
| [Simulation and profile checks](Source/HouseRunner/Private/Game/RunnerChecks.cpp) | RunnerChecks passed simulation, input, menus, data banks, profiles and Survival with rendering disabled. |
| Ranked Survival replay | RunnerDay passed 72,000 consecutive fixed steps. Solwing reached dawn with 66 HP, 55 kills and 11 scares. The 18 additional Medium and Hard starts covered 84,520 steps with 15 defeats. These figures describe specific replays of the published package. [Later source](#one-replay-on-every-host) gives different totals. |
| [Dog-bed collision](Source/HouseRunner/Private/Game/RunnerBedChecks.cpp) | The staged client ran offscreen at 1280 × 800, DX12 SM6, reduced-memory Balanced at 80% scene scale. All 20 query surfaces registered. The 72 routes and 24,954 native moves included 20 supported drops, a partial breach and repair. No front sweeps passed through, no interior placements were accepted and no assertions failed. |

Both client runs reached their pass markers and completed shutdown. Both logged a toolset registration warning for the CSV profiler. Sound was disabled. These checks leave physical audio, interactive play through the launcher, other collision combinations, long-session stability, a clean-machine install, signing and Shipping builds unverified.

The published ZIP predates the [portability changes](../RELEASE.md#source-changes-after-the-v090-package) to the simulation. Rebuild both Windows targets and repeat the two client runs below before packaging the current source.

## Repeat the checks

Use a disposable copy of the staged tree from the [Windows instructions](README.md#cook-and-stage). Close any active game first. Set `$stage` to the copy's parent directory containing `Windows`. The checks use a temporary profile. The second run needs a graphics device and may write a screenshot in the copy.

```powershell
$client = (Resolve-Path "$stage\Windows\HouseRunner\Binaries\Win64\HouseRunner.exe").Path
function Invoke-HouseRunnerCheck([string]$Flags, [string[]]$Required) {
    $log = Join-Path $env:TEMP ("HouseRunner-" + [guid]::NewGuid() + ".log")
    $arguments = '-RunnerTestProfile -unattended -nosound -nosplash ' + $Flags + ' -abslog="' + $log + '"'
    $process = Start-Process -FilePath $client -WorkingDirectory (Split-Path $client) -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(300000)) { throw "Check PID $($process.Id) before retrying. See $log" }
    $result = Get-Content -LiteralPath $log -Raw -ErrorAction Stop
    if ($process.ExitCode -ne 0 -or $result -match ': (Error|Fatal):|Fatal error:|Runner failed|Ensure condition failed') {
        throw "Client check failed. See $log"
    }
    foreach ($marker in $Required) {
        if (!$result.Contains($marker)) { throw "Missing $marker in $log" }
    }
    Write-Output "Passed. Log saved to $log"
}
Invoke-HouseRunnerCheck '-RunnerChecks -RunnerDay -nullrhi' @('PASS RunnerChecks', 'PASS RunnerDay: 72000')
Invoke-HouseRunnerCheck '-RunnerTour -RunnerBedTest -windowed -RenderOffScreen -ResX=1280 -ResY=800' @('Dog bed query surfaces: 20 of 20', 'routes 72,', 'supported drops 20', 'failures 0', 'PASS RunnerBedTest')
```

## Ubuntu and macOS checks

The [experimental Ubuntu and macOS builds](README.md#ubuntu-and-macos-builds) target the same game and assets. The Windows results above describe the original release. Each port needs its own UE 5.9.0 editor and game builds, Apartment cook, package verification, client tests and interactive play.

| Check | Recorded evidence | Limits |
| --- | --- | --- |
| Ubuntu 24.04.5 x86-64 | The simulation, math checksum and ranked day passed with GCC 13.3.0, Clang 20.1.2 and Clang 18.1.3 with libc++. A separate Clang run with address and undefined behavior checks reported nothing. Each build compiles 46 sources. | The test supplies display queries and runs without an Unreal pawn. |
| macOS 15.8.3 arm64 | The same simulation, checksum and ranked day passed [on a hosted Apple silicon Mac](https://github.com/LeEz1219/HouseRunner/actions/runs/52460915200) with Apple Clang 17. An [earlier run](https://github.com/LeEz1219/HouseRunner/actions/runs/52453076206) also matched all 5,287 authored packages and 208 loose files. | The UE job was skipped. Cooking, signing, Metal rendering, input and playability remain unverified. |
| Linux arm64 | GCC 13 produced the same replay under QEMU. | An emulated cross-check of the simulation. There is no Linux arm64 target. |
| Ubuntu data and tools | The asset preflight matched 5,287 authored packages and 208 loose files. All eight packaging fixtures passed. Readers checked 103 character sources and 4,838 fracture records. | The fixtures use simulated packages. The native build stopped before UnrealBuildTool because UE was absent. The host also lacked a usable Vulkan device. |
| Additional Clang diagnostics | Four parameters shadowed a member or the C library's `daylight`. UnrealBuildTool is expected to reject that under Clang, and MSVC accepts it. They are renamed, and the standalone checks now treat a shadowed name as an error. An earlier `-Wall -Wextra -Werror` check passed for 42 of 46 sources. | Eleven unused declarations remain in unchanged `fauna_render.cpp`, `forge.cpp`, `guide.cpp` and `showcase.cpp`. These diagnostics came from the host compiler outside UnrealBuildTool. |

### One replay on every host

`--day` plays the ranked day and the 18 Medium and Hard starts used by `-RunnerDay`. Every build listed above printed the same line.

> Solwing reached dawn with 96 hp, 54 kills, 11 scares / 18 Medium and Hard starts, 84779 steps, 15 defeats

Before the [portability changes](../RELEASE.md#source-changes-after-the-v090-package) the same seed ended with 47 HP under GCC, 35 under Clang and 56 under Clang with libc++. The published Windows package recorded 66. A Windows build of the current source should print the line above. That run has not been made yet. A later change to combat, pacing or movement can change the totals. They should still agree between hosts.

### Graphics memory on each system

The [detail presets](Source/HouseRunner/Private/RunnerQualitySettings.cpp) use smaller caches and scales on a GPU with less memory. Epic documents [`DedicatedVideoMemory`](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/RHI/FRHIGlobals/FGpuInfo) for D3D11 and D3D12 only, so the ports find the size another way.

| System | Memory compared with the preset thresholds |
| --- | --- |
| Windows | Dedicated video memory from D3D, as in the published package |
| Ubuntu | Dedicated memory reported by the Vulkan RHI. An integrated GPU or an unknown size keeps the reduced settings. |
| macOS | Two thirds of the shared memory. A 16 GB Mac gets full Balanced and reduced High. |

The selection was compiled and exercised with stand-ins for the engine calls. On hardware compare the `Graphics memory` line in the client log with the card.

### Earlier Windows regression

The Windows regression used a separate Development stage and test profiles. The packaged simulation and offscreen DX12 bed test passed with 72 routes, 20 supported drops, 24,954 native moves and zero failures. These runs preceded the explicit empty-vector initializer. Both Windows targets compiled again after that change. The regression left network features and physical audio untested.

### Standalone checks

Run from the repository root. The next three commands work without UE or materialized LFS files. Use an installed C++20 compiler, for example with `CXX=clang++`. The Python tests use temporary fixtures, including simulated package layouts and subprocess results.

```sh
python3 UE5/Tests/test_native_port.py -v
python3 UE5/Tools/portable_checks.py --profiles-only
python3 UE5/Tools/portable_checks.py --compile-only
```

With the release assets materialized, run the following checks. Preflight hashes the exact paths and contents of 5,287 authored packages and 208 loose files, including the notices as checked out with LF. It rejects Git LFS pointers, missing data and altered files. It never regenerates assets. If it fails, inspect the checkout before opening the editor.

```sh
python3 UE5/Tools/native_port.py preflight
python3 UE5/Tools/portable_checks.py --day
```

The [standalone executable](Tests/PortableChecks.cpp) compiles the UE project's gameplay sources, loads the real banks and calls `Session::checks`. It first compares the [simulation math](Source/HouseRunner/Private/Game/steady.hpp) with a recorded checksum. `--day` adds the ranked day and pack starts and prints a `REPLAY` line to compare between hosts. The executable uses no live pawn, supplies fixed display queries and checks contact CRCs without Unreal Core. It checks CPU gameplay, input, menus, profile recovery, collision data and in-memory audio. This provides no evidence of Unreal compilation, cooking, rendering, hardware audio or live Chaos contact. No balance sweep is included.

### Packaged client checks

Use the [native build steps](README.md#cook-and-stage-on-the-native-host) to set `target` and create a fresh `stage` first. In the same shell, run

```sh
python3 UE5/Tools/native_port.py smoke "$target" --stage "$stage"
```

Smoke uses a disposable copy, an isolated `-UserDir`, `-RunnerTestProfile` and `-nosound`. It requires a clean exit and log markers for 726 updated contact surfaces, `PASS RunnerChecks` and shutdown. This exercises the packaged client with `-nullrhi`. Logs remain beside the stage. On a host with a graphical session run the following instead to include the live pawn and graphics test.

```sh
python3 UE5/Tools/native_port.py smoke "$target" --stage "$stage" --render
```

Look for the correct RHI, 4,838 fracture records, 20 of 20 bed surfaces, 72 routes, 20 supported drops, positive native moves, zero failures and `PASS RunnerBedTest`. Record the commit or patch hash, OS, CPU, SDK, GPU, driver, build output, return codes and markers separately for each host. Redact personal paths before sharing logs.

Finally launch the Linux script or Mac app normally from a separate test account. Check the title screen, F3/F4, fullscreen, flight, grip, audio, both game modes, fracture and repair. Restart and verify profile persistence outside the installation. The game honors UE's redirected Saved directory. When UE would write into the project, the packaged Linux and Mac clients use the user's settings directory instead. Check a fresh profile against Windows defaults, a read-only install and a path with spaces and non-ASCII text. Network connectivity is outside the smoke tests.

### macOS Actions after review

The [macOS workflow](../.github/workflows/ue5-macos.yml) reads repository contents and has no publish job. [GitHub evaluates push workflows from the pushed ref](https://docs.github.com/en/actions/concepts/workflows-and-actions/workflows). A reviewed commit containing this file can run on one of the exact check branches below, without changing the default branch or creating a tag. Use a normal branch push only after review. A pull request or a push of the port source to `main` would also invoke the [v0.2.0 CMake jobs](../.github/workflows/platforms.yml), including package installation and balance checks. [Manual dispatch requires the workflow on the default branch](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow).

| Isolated branch | Suite | Evidence if successful |
| --- | --- | --- |
| `checks/ue5-mac-link-0.9.0` | link | Hosted arm64 packaging tests, profile checks and standalone link, no LFS assets |
| Manual dispatch only | replay | Hosted arm64 checks and the ranked day. The three data banks come from the v0.9.0 release ZIP, so the run uses no Git LFS bandwidth. |
| `checks/ue5-mac-standalone-0.9.0` | standalone | Hosted arm64 checks and the ranked day with a full preflight. Downloads all 2.3 GB of LFS assets. |
| `checks/ue5-mac-native-0.9.0` | native | Dedicated Mac builds and stages UE, checks the bundle and runs the packaged null-RHI test |
| `checks/ue5-mac-native-render-0.9.0` | native-render | Dedicated Mac also runs the rendered test |

The hosted jobs use [macos-15](https://docs.github.com/en/actions/reference/runners/github-hosted-runners). The native jobs need a provisioned runner labeled `macos-ue59-arm64` with UE, Xcode, Metal, Git LFS and `UE_ENGINE` already configured. Use trusted reviewed code and an isolated disposable machine. Follow [GitHub's runner security guidance](https://docs.github.com/en/actions/reference/security/secure-use) before connecting a runner to a public repository. A queued job, a skipped job or a standalone pass leaves the native package unverified.

## Earlier performance measurements

An earlier Windows Development build ran a scripted route on an RTX 3050 Laptop GPU with 4 GB VRAM, Core i9-13900H and 32 GB RAM. At 1920 × 1200 on Performance, with VSync off, the four Exploration views averaged **42.64 FPS**. Survival averaged **38.82 FPS** with 25 hunters and **28.68 FPS** with 40. These are controller tick intervals over short, warmed samples. The v0.9.0 checks above did not repeat the benchmark.

Use Performance on this 4 GB class of GPU. Balanced and High can exceed the available memory budget. An earlier unrestricted High launch ended in a GPU fault. The cause remains uncertain. [Preset settings](Source/HouseRunner/Private/RunnerQualitySettings.cpp) reduce allocations on smaller cards, but High stability and preset switching remain unverified here. The 3 GB, 8 GB and 12–16 GB targets lack hardware validation.

## Screenshot provenance

The [apartment](../docs/ue5/apartment.png), [living area](../docs/ue5/living.png), [wall art](../docs/ue5/corner.png), [Garnet](../docs/ue5/garnet.png) and [Pearl](../docs/ue5/pearl.png) are 1280 × 800 Unreal Engine 5.9.0 editor captures from an isolated, byte-identical copy of the [Apartment map](Content/HouseRunner/Apartment.umap). They use inspection cameras, 1,024 virtual shadow pages and 24-pixel Lumen probe spacing on the 4 GB GPU. The editor reported a handled assertion about a missing real-time viewport override and completed the capture sequence. These views show the authored scene. They do not establish in-game camera framing, unrestricted High quality or packaged performance.
