# Contributing to HouseRunner

## UE5 Rebuild v0.9.0

Start with the [Win64 Development build](UE5/README.md). Fetch the Git LFS assets before opening the Unreal Engine 5.9 project. Work on a separate branch and keep generated binaries, caches, logs, profiles and private credentials out of the change. Preserve the original assets before running authoring tools.

Describe the symptom, hero, mode, location and steps to reproduce it. Include the OS, CPU architecture, GPU, graphics API, driver, detail preset and actual output size for rendering issues. Remove personal paths and account details from logs. Use a separate test profile to protect local records. Check the [player guide](UE5/PLAYER_GUIDE.md) and [verification instructions](UE5/VERIFICATION.md). Report standalone checks, native compilation, packaged tests and interactive play separately, with the revision and any gaps.

Update the repository Markdown and preview both documentation exports when changing player-facing behavior. GitHub Wiki pages are generated, so a direct edit there can be overwritten. For experimental Ubuntu and macOS checks, use the [build instructions](UE5/README.md#ubuntu-and-macos-builds) and [platform checks](UE5/VERIFICATION.md#ubuntu-and-macos-checks).

Keep a seed's outcome the same on every system. In UE5 simulation code use the math in [steady.hpp](UE5/Source/HouseRunner/Private/Game/steady.hpp), make each random draw in its own statement and break sorting ties. Run `python3 UE5/Tools/portable_checks.py --day` and compare the `REPLAY` line with the [recorded one](UE5/VERIFICATION.md#one-replay-on-every-host). If a gameplay change alters the totals, update the record and say so.

### Wiki publication

Update the [six guides](README.md#six-guides) in place. Keep their order, galleries and working examples. Identify the game version, engine and platform where the steps differ. [The exporter](tools/wiki_export.py) builds **Home**, **_Sidebar** and **Release-overview** from the repository. Keep images with the source. The wiki displays images from `main`.

Run `python tools/wiki_export.py ../wiki-preview` in the repository with a fresh preview destination. Compare that output with the current wiki before applying changes. Preserve wiki edits, including the filenames of the seven UE5 pages. Their hyphens are U+2010. Ordinary hyphens would create different pages. Review links, screenshots, navigation and the content of each guide before publishing any wiki changes.

The [workflow](.github/workflows/wiki.yml) prepares a Markdown artifact on documentation pushes to `main`. Publishing the native wiki is a separate operation. A manual dispatch from `main` can publish the GitHub Pages site.

## Contributing to v0.2.0 with SDL2 and OpenGL

The following instructions cover the SDL/OpenGL game and its CMake tests.

Start with [a source build](06-Build-TheGame-.md) and check that the unchanged game starts. Use a branch for each independent change. A useful pull request explains the symptom, how to reproduce it, what changed and which platforms you tested.

## Make a bug report reproducible

- Include the release name, OS, CPU architecture, graphics card and first error. Leave out usernames, local paths and account information.
- For gameplay include mode, hero, travel point, difficulty, day lengths and seed when available. Include the actions just before the failure. A small screenshot of the Director overlay is useful for pursuit problems.
- Compare an untouched copy. If your profile may matter, close the game and back up the `houserunner` settings folder before trying defaults. Preserve your best times.

## Code and tests

Keep simulation decisions on the 120 Hz tick and inside [World](src/world.hpp), which must not use the renderer, sound, settings or SDL. The build enforces this. Keep the audio callback independent of the frame renderer. Preserve the ordering of creature IDs, the profile migration logic and on-disk formats unless you supply a migration and tests. Fixes to the game should include a regression test alongside the closest case in [tests](tests).

On Ubuntu follow the [full CMake test setup](06-Build-TheGame-.md#checks-for-maintainers), then run `ctest --test-dir Build/Ubuntu --output-on-failure`. Run `--test --size 640x360` on each graphics platform you can access. For a balance change, compare the same seeds and report the time cap, number still alive and individual failure cases. For renderer work, check camera movement, the three quality settings, both phosphors, menu returns and repaired geometry. See the [source guide](01-Source-Code-Deep-Dive.md).

## Art and audio

Work in a copy of the Blender studio. Export first without edits and compare with the checked-in bank. Change one design, export again and review movement in the guide and actual game. Include the editable source, bank, changed sounds, attribution and a before/after view where appropriate. Avoid editor backups, temporary renders, builds and raw uncompressed copies of the apartment. The [workshop](03-Character-Art-Gallery.md) covers the different export formats.

## Documentation

Edit Markdown in the repository. The [searchable wiki](https://leez1219.github.io/HouseRunner/) is generated from these pages. Check relative links from the containing document, including image names on case-sensitive systems. Label historical experiments with their cohort and rules and keep proposed studies separate from observations.

For a local site preview, install `mkdocs-material==9.6.22` in a Python environment and run `python3 tools/build_wiki.py`, then `python3 -m http.server 8080 --directory .build-wiki/site`. Open [the local preview](http://localhost:8080/). The separate command `python3 tools/wiki_export.py ../wiki-preview` prepares a flat Markdown mirror for GitHub's native Wiki. It never pushes changes.
