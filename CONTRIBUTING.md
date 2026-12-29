# Contributing to HouseRunner

## UE5 Rebuild v0.9.0

Start with the [Win64 Development build](UE5/README.md). Fetch the Git LFS assets before opening the Unreal Engine 5.9 project. Work on a separate branch and keep generated binaries, caches, logs, profiles and private credentials out of the change. Preserve the original assets before running authoring tools.

Describe the symptom, hero, mode, location and steps to reproduce it. Include the OS, CPU architecture, GPU, graphics API, driver, detail preset and actual output size for rendering issues. Remove personal paths and account details from logs. Use a separate test profile to protect local records. Check the [player guide](UE5/PLAYER_GUIDE.md) and [verification instructions](UE5/VERIFICATION.md). Report standalone checks, native compilation, packaged tests and interactive play separately, with the revision and any gaps.

Update the repository Markdown and preview both documentation exports when changing player-facing behavior. GitHub Wiki pages are generated, so a direct edit there can be overwritten. For experimental Ubuntu and macOS checks, follow the [native port guide](UE5/NATIVE_PORTS.md).

### Wiki publication

Edit [the overview](README.md) for the content of **Release-overview**. [The exporter](tools/wiki_export.py) builds **Home** from its introduction and screenshots, generates **UE5-Rebuild** from [the Windows guide](UE5/README.md) and creates **_Sidebar**. Commit images under `docs/ue5/` with the source. Wiki images point to `main`. Preview with `python tools/wiki_export.py ../wiki-preview`.

After merging the repository change, update a clean wiki checkout and export again from the merged `main` into it. Compare the diff with the preview, preserve hand-written pages and publish the reviewed Markdown under your own account on the wiki’s `master` branch. The [workflow](.github/workflows/wiki.yml) prepares an artifact on documentation pushes. It no longer writes to the native wiki on `gollum` events or pushes. A manual dispatch from `main` publishes the separate GitHub Pages site.

## Legacy v0.2.0 contributions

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
