# Contributing to HouseRunner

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
