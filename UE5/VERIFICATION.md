# HouseRunner v0.9.0 · Windows verification

[Build and stage](README.md) · [Player guide](PLAYER_GUIDE.md) · [Release notes](../RELEASE.md)

## Current Windows build

Both [Unreal project settings](Config/DefaultGame.ini) and the [in-game version](Source/HouseRunner/Private/Game/game.hpp) specify **0.9.0**. These checks used Unreal Engine 5.9.0 on Windows 11 x64, Win64 Development, MSVC 14.44.35230 and Windows SDK 10.0.26100.0.

| Check | Recorded outcome |
| --- | --- |
| Editor and game | HouseRunnerEditor and HouseRunner compiled successfully. |
| Cook and stage | BuildCookRun cooked the Apartment map and staged the Windows package. AutomationTool returned 0. |
| [Simulation and profile checks](Source/HouseRunner/Private/Game/RunnerChecks.cpp) | RunnerChecks passed simulation, input, menus, data banks, profiles and Survival with rendering disabled. |
| Ranked Survival replay | RunnerDay passed 72,000 consecutive fixed steps. Solwing reached dawn with 66 HP, 55 kills and 11 scares. The 18 additional Medium and Hard starts covered 84,520 steps with 15 defeats. These figures describe specific replays. |
| [Dog-bed collision](Source/HouseRunner/Private/Game/RunnerBedChecks.cpp) | The staged client ran offscreen at 1280 × 800, DX12 SM6, reduced-memory Balanced at 80% scene scale. All 20 query surfaces registered. The 72 routes and 24,954 native moves included 20 supported drops, a partial breach and repair. No front sweeps passed through, no interior placements were accepted and no assertions failed. |

Both client runs reached their pass markers and completed shutdown. Both logged a toolset registration warning for the CSV profiler. Sound was disabled. These checks leave physical audio, interactive play through the launcher, other collision combinations, long-session stability, a clean-machine install, signing and Shipping builds unverified. Ubuntu and macOS ports are deferred.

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

## Earlier performance measurements

An earlier Windows Development build ran a scripted route on an RTX 3050 Laptop GPU with 4 GB VRAM, Core i9-13900H and 32 GB RAM. At 1920 × 1200 on Performance, with VSync off, the four Exploration views averaged **42.64 FPS**. Survival averaged **38.82 FPS** with 25 hunters and **28.68 FPS** with 40. These are controller tick intervals over short, warmed samples. The v0.9.0 checks above did not repeat the benchmark.

Use Performance on this 4 GB class of GPU. Balanced and High can exceed the available memory budget. An earlier unrestricted High launch ended in a GPU fault. The cause remains uncertain. [Preset settings](Source/HouseRunner/Private/RunnerQualitySettings.cpp) reduce allocations on smaller cards, but High stability and preset switching remain unverified here. The 3 GB, 8 GB and 12–16 GB targets lack hardware validation.

## Screenshot provenance

The [apartment](../docs/ue5/apartment.png), [living area](../docs/ue5/living.png), [wall art](../docs/ue5/corner.png), [Garnet](../docs/ue5/garnet.png) and [Pearl](../docs/ue5/pearl.png) are 1280 × 800 Unreal Engine 5.9.0 editor captures from an isolated, byte-identical copy of the [Apartment map](Content/HouseRunner/Apartment.umap). They use inspection cameras, 1,024 virtual shadow pages and 24-pixel Lumen probe spacing on the 4 GB GPU. The editor reported a handled assertion about a missing real-time viewport override and completed the capture sequence. These views show the authored scene. They do not establish in-game camera framing, unrestricted High quality or packaged performance.
