# HouseRunnerV0.1.0 release notes

[Downloads and checksums](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.1.0) · [Build and test](docs/06-Build-TheGame-.md) · [Player guide](docs/02-Game-Guide.md)

This is the first versioned HouseRunner distribution based on demo 3.9. The title, menus, help text, Windows version resource and app bundle carry the release version. The executable name remains HouseRunner. Existing settings and personal records keep their versioned `demo3.conf` format.

## Changes for this release

- The Ubuntu build keeps the Linux GPU selection and recovery path. A build helper restores the full apartment using a checksum-verified ZIP. Git LFS is unnecessary.
- Windows uses native executable discovery, Unicode preferences, a driver-resolved OpenGL function table, a 64-bit buffer size and statically linked SDL2. The balance tool runs sequentially there.
- On M-series chips the native app uses the macOS OpenGL framework and a 4.1 core context, looks for its data inside the app and uses the system GPU selection. The build checks the signature and architecture.
- All builds use the supplied runtime art, sounds, collision mesh and navigation data. The three editable Blender projects match the source copies. The simulation preserves the demo's timing and combat tuning.

## Evidence and scope

See the [native platform workflow](https://github.com/LeEz1219/HouseRunner/actions/runs/50418102721). The release packages come from the platform build of commit [2d716f3](https://github.com/LeEz1219/HouseRunner/commit/2d716f3). Later documentation and wiki tooling do not change the game executable or data.

| Check | What was exercised |
|---|---|
| Ubuntu 26.04 x86-64 locally | `make -j6 check check-lighting`, including profile migration, startup/restart, controller logic, offscreen graphics, navigation bake, room collision, combat, audio rendering and both Python suites |
| Ubuntu 24.04 runner | Compiled the program and ran the full Makefile check and lighting targets before packaging |
| Windows x64 | MSYS2 UCRT64 build and two simulated sessions on the Windows runner. Additional MinGW cross-build and hidden-window integration tests under Wine 10 with Mesa Intel graphics on Ubuntu |
| Apple silicon | Native ARM64 build, local signature verification, two simulated sessions and packaging on the macOS 15 runner |
| Reproducibility on Ubuntu | All 7,821 isolated calibration rows and 429 full-session rows matched the demo 3.9 baseline byte for byte. The sessions include 99 each on Easy, Medium and Hard, 99 first-day Medium trials and 33 short cycles. See [commands, limits and statistics](docs/05-Balancing-Methods.md). |
| Character assets | Three re-exported Blender banks and 190 regenerated wildlife and apparition WAV files matched the shipped versions. The [gallery](docs/03-Character-Art-Gallery.md) includes the test setup and limits. |

Bot replays measure repeatability of the tested build. They do not estimate the survival rate of a human player. The [AI analysis](docs/04-GameAI-Deep-Dive.md) reports conditional results and counterexamples. The capped weighted search can return a partial route and has no general shortest-path guarantee.

## Known limits

The Windows executable has no publisher signature. The Mac application uses ad hoc signing without Apple notarization. The [source instructions](docs/06-Build-TheGame-.md) cover local builds. Automated graphics tests cannot confirm comfortable play, physical audio output or controller feel on every machine. Keyboard and mouse are the intended inputs.

Both game modes include sudden visual scares and sharp audio. The scare slider controls volume. It does not remove the visuals. The three editable studios cover characters, wildlife and jump scares. The separate apartment authoring inputs and an Unreal project are outside this package. The Unreal transfer chapter is a proposed workflow.

Earlier demo screenshots and reports are preserved in the documentation for comparison. The [release overview](README.md) shows the current title. See [credits and notices](NOTICES.md) for component licensing.
