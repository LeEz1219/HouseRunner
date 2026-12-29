# HouseRunner 0.9.0 on Ubuntu and macOS

**Experimental. Neither native package has been verified.** These targets share the [UE 5.9.0 project](HouseRunner.uproject), Development configuration, Apartment map, 120 Hz gameplay, characters, audio and version 6 profiles from the [Windows game](README.md). The root CMake project and its platform workflows cover v0.2.0.

The ports build on the published `v0.9.0` commit `f7343d91a2f54a6abeadca94162516f3f91f84a9`. The original Windows source at `ca2c7743701f41bc9a63bb77593a5106434d32bb` has [the same project and assets](https://github.com/LeEz1219/HouseRunner/compare/ca2c7743701f41bc9a63bb77593a5106434d32bb...f7343d91a2f54a6abeadca94162516f3f91f84a9). Use a checkout containing the port changes. Keep the verified Windows checkout, staged files, player saves and distribution ZIP separate.

See [platform verification](VERIFICATION.md#ubuntu-and-macos-checks) for the Ubuntu compiler results, remaining warnings and native build blockers. A playable release needs a native package and hands-on testing on each target.

## Choose a host

| First target | Required for native testing | What to inspect |
| --- | --- | --- |
| Ubuntu x86-64 | Native UE 5.9.0 editor, Linux toolchain matching the engine's `Linux_SDK.json` (v26 Clang 20.1.8 here), Vulkan SM6 GPU and driver for graphics | Exact path casing, launch permissions, mouse capture and Vulkan rendering |
| macOS arm64 | Native Apple silicon UE 5.9.0 editor, compatible Xcode and Metal tools, Metal SM6 hardware for graphics | Bundle paths, local signature, Retina scaling, modifier keys and mouse capture |

Use a non-root account and a separate source tree on the native filesystem. Have Python 3.9+, Git LFS and the required build tools available first. The helpers do not install an engine or SDK. Close the editor during builds. Leave space for a full cook, stage and disposable test copy.

The [target settings](Config/DefaultEngine.ini) keep Nanite, virtual shadow maps and software Lumen. The [Linux](Config/Linux/LinuxEngine.ini) and [Mac](Config/Mac/MacEngine.ini) overrides select standard sorted transparency. Check layered glass, posters, fabrics and HUD composition against Windows. The Windows DX12 settings remain in place. The Mac bundle ID is provisional and signing is for local execution only. Intel Macs, Linux arm64, SM5 fallbacks, Shipping and notarization are outside these checks.

## Separate the checks

Run from the repository root. The first three commands work without UE or materialized LFS files. Use an installed C++20 compiler, for example with `CXX=clang++`. The Python tests use temporary fixtures, including simulated package layouts and subprocess results.

```sh
python3 UE5/Tests/test_native_port.py -v
python3 UE5/Tools/portable_checks.py --profiles-only
python3 UE5/Tools/portable_checks.py --compile-only
```

With the release assets materialized, run the following checks. Preflight hashes the exact paths and contents of 5,287 authored packages and 208 loose files, including the notices as checked out with LF. It rejects Git LFS pointers, missing data and altered files. It never regenerates assets. If it fails, inspect the checkout before opening the editor.

```sh
python3 UE5/Tools/native_port.py preflight
python3 UE5/Tools/portable_checks.py
```

The [standalone executable](Tests/PortableChecks.cpp) compiles the UE project's gameplay sources, loads the real banks and calls `Session::checks(false)`. It uses no live pawn, supplies fixed display queries and checks contact CRCs without Unreal Core. It checks CPU gameplay, input, menus, profile recovery, collision data and in-memory audio. This provides no evidence of Unreal compilation, cooking, rendering, hardware audio or live Chaos contact. No balance sweep or extended day replay is included.

## Build and run a native package

Set `UE_ENGINE` to the installed engine's **Engine** directory. Choose one target, `Linux` on Ubuntu or `Mac` on macOS. The examples use a fresh destination. The [helper](Tools/native_port.py) refuses an existing build destination. The `plan` command only prints the editor, game and BuildCookRun commands and works on other hosts.

```sh
target=Linux   # On Apple silicon use target=Mac
stage="$(mktemp -d "$HOME/HouseRunner-0.9.0-XXXXXX")/stage"
python3 UE5/Tools/native_port.py plan "$target" --engine "$UE_ENGINE" --stage "$stage"
python3 UE5/Tools/native_port.py build "$target" --engine "$UE_ENGINE" --stage "$stage"
python3 UE5/Tools/native_port.py smoke "$target" --stage "$stage"
```

Build compiles both targets, cooks `/Game/HouseRunner/Apartment`, stages Pak and IoStore containers, and verifies the result. Repeat just the layout check with `verify "$target" --stage "$stage"`. Keep the whole Linux tree including `Linux/HouseRunner.sh`, the x86-64 executable and Engine libraries. On Mac verify the arm64 executable and signature of `Mac/HouseRunner.app`. The expected Mac game content is inside `Contents/UE/HouseRunner/Content`. Preserve executable modes, symlinks, containers, notices and loose `RunnerData`. Never copy Windows cooked files into these packages.

Smoke uses a disposable copy, an isolated `-UserDir`, `-RunnerTestProfile` and `-nosound`. It requires a clean exit and log markers for 726 updated contact surfaces, `PASS RunnerChecks` and shutdown. This exercises the packaged client with `-nullrhi`. Logs remain beside the stage. On a host with a graphical session run the following instead to include the live pawn and graphics test.

```sh
python3 UE5/Tools/native_port.py smoke "$target" --stage "$stage" --render
```

Look for the correct RHI, 4,838 fracture records, 20 of 20 bed surfaces, 72 routes, 20 supported drops, positive native moves, zero failures and `PASS RunnerBedTest`. Record the commit or patch hash, OS, CPU, SDK, GPU, driver, build output, return codes and markers separately for each host. Redact personal paths before sharing logs.

Finally launch the Linux script or Mac app normally from a separate test account. Check the title screen, F3/F4, fullscreen, flight, grip, audio, both game modes, fracture and repair. Restart and verify profile persistence outside the installation. The game honors UE's redirected Saved directory. When UE would write into the project, the packaged Linux and Mac clients use the user's settings directory instead. Check a fresh profile against Windows defaults, a read-only install and a path with spaces and non-ASCII text. Network connectivity is outside the smoke tests.

## macOS Actions after review

The [workflow](../.github/workflows/ue5-macos.yml) reads repository contents and has no publish job. [GitHub evaluates push workflows from the pushed ref](https://docs.github.com/en/actions/concepts/workflows-and-actions/workflows). A reviewed commit containing this file can run on one exact check branch below, without changing the default branch or creating a tag. Use a normal branch push only after review. A pull request would also invoke the legacy workflow. [Manual dispatch requires the workflow on the default branch](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow).

| Isolated branch | Suite | Evidence if successful |
| --- | --- | --- |
| `checks/ue5-mac-link-0.9.0` | link | Hosted arm64 packaging tests, profile checks and standalone link, no LFS assets |
| `checks/ue5-mac-standalone-0.9.0` | standalone | Hosted arm64 checks with LFS and the standalone simulation |
| `checks/ue5-mac-native-0.9.0` | native | Dedicated Mac builds and stages UE, checks the bundle and runs the packaged null-RHI test |
| `checks/ue5-mac-native-render-0.9.0` | native-render | Dedicated Mac also runs the rendered test |

The hosted jobs use [macos-15](https://docs.github.com/en/actions/reference/runners/github-hosted-runners). The native jobs need a provisioned runner labeled `macos-ue59-arm64` with UE, Xcode, Metal, Git LFS and `UE_ENGINE` already configured. Use trusted reviewed code and an isolated disposable machine. Follow [GitHub's runner security guidance](https://docs.github.com/en/actions/reference/security/secure-use) before connecting a runner to a public repository. A queued job, a skipped job or a standalone pass leaves the native package unverified.
