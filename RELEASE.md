# HouseRunnerV0.1.0 release notes

[Downloads and checksums](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.1.0) · [Build and test](docs/06-Build-TheGame-.md) · [Player guide](docs/02-Game-Guide.md)

This is the first versioned HouseRunner distribution based on demo 3.9. The title, menus, help text, Windows version resource and app bundle carry the release version. The executable name remains HouseRunner. Existing settings and personal records keep their versioned `demo3.conf` format.

## Changes for this release

- The Ubuntu build keeps the Linux GPU selection and recovery path. A build helper restores the full apartment using a checksum-verified ZIP. Git LFS is unnecessary.
- Windows uses native executable discovery, Unicode preferences, a driver-resolved OpenGL function table, a 64-bit buffer size and statically linked SDL2. The balance tool runs sequentially there.
- On M-series chips the native app uses the macOS OpenGL framework and a 4.1 core context, looks for its data inside the app and uses the system GPU selection. The build checks the signature and architecture.
- All builds use the supplied runtime art, sounds, collision mesh and navigation data. The three editable Blender projects match the source copies. The simulation preserves the demo's timing and combat tuning.

## Evidence and scope

The three player ZIPs came from the [native build](https://github.com/LeEz1219/HouseRunner/actions/runs/50418102721) of [2d716f3](https://github.com/LeEz1219/HouseRunner/commit/2d716f3). That workflow was stopped after packaging during the long Mac graphics suite. The [separate Windows and Mac package checks](https://github.com/LeEz1219/HouseRunner/actions/runs/50419055665) passed on the actual downloads. The following changes to tests, documentation and wiki tooling leave game code and data unchanged.

Each player ZIP passed an integrity check. The runtime files match the source assets, with the apartment expanded and text licenses using the repository's line endings. A clean source ZIP in a folder containing spaces was also built, started and tested on Ubuntu.

| Check | What was exercised |
|---|---|
| Ubuntu 26.04 x86-64 locally | `make -j6 check check-lighting`, including profile migration, startup/restart, controller logic, offscreen graphics, navigation bake, room collision, combat, audio rendering and both Python suites |
| Ubuntu 24.04 runner | Compiled the program and ran the full Makefile check and lighting targets before packaging |
| Windows x64 | MSYS2 UCRT64 build and two simulated sessions on Windows. The packaged EXE passed all eight hidden-window test groups on Windows with Mesa llvmpipe and on Ubuntu under Wine 10 with Mesa Intel graphics. The test driver is separate from the ZIP. |
| Apple silicon | Native ARM64 build, verified ad hoc signature, two simulated sessions and an extracted-app gameplay capture using OpenGL 4.1 on the macOS 15 runner |
| Reproducibility on Ubuntu | All 7,821 isolated calibration rows and 429 full-session rows matched the demo 3.9 baseline byte for byte. The sessions include 99 each on Easy, Medium and Hard, 99 first-day Medium trials and 33 short cycles. See [commands, limits and statistics](docs/05-Balancing-Methods.md). |
| Character assets | Three re-exported Blender banks and 190 regenerated wildlife and apparition WAV files matched the shipped versions. The [gallery](docs/03-Character-Art-Gallery.md) includes the test setup and limits. |

Bot replays measure repeatability of the tested build. They do not estimate the survival rate of a human player. The [AI analysis](docs/04-GameAI-Deep-Dive.md) reports conditional results and counterexamples. The capped weighted search can return a partial route and has no general shortest-path guarantee.

## Apple silicon graphics check

![Cindercrest on the coffee table in the ARM64 Mac application](docs/macOS-arm64.png)

The Mac runner used Apple Software Renderer. At 640 × 360 in Performance mode, the six frames for this capture took about 105 seconds after initialization. The image verifies that the released application found the apartment, loaded its shaders and rendered the character, map and interface. The hosted worker lacks hardware acceleration. This does not measure frame rate on an M-series GPU. The complete Mac graphical test remains unverified. Run the [extended test](docs/06-Build-TheGame-.md#test-your-copy) on a local Mac to exercise the whole suite.

## Known limits

The Windows executable has no publisher signature. The Mac application uses ad hoc signing without Apple notarization. The [source instructions](docs/06-Build-TheGame-.md) cover local builds. Automated graphics tests cannot confirm comfortable play, physical audio output or controller feel on every machine. Keyboard and mouse are the intended inputs.

Both game modes include sudden visual scares and sharp audio. The scare slider controls volume. It does not remove the visuals. The three editable studios cover characters, wildlife and jump scares. The separate apartment authoring inputs and an Unreal project are outside this package. The Unreal transfer chapter is a proposed workflow.

Earlier demo screenshots and reports are preserved in the documentation for comparison. The [release overview](README.md) shows the current title. See [credits and notices](NOTICES.md) for component licensing.
