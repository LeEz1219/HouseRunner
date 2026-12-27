# Apartment navigation bake

The game ships with `assets/apartment.nav`. After [building the Ubuntu test suite](../../06-Build-TheGame-.md#checks-for-maintainers), run `ctest --test-dir Build/Ubuntu --output-on-failure -R 'nav|director|climb'` to recompute the grid in memory, compare it with the shipped file and exercise the runtime solver. Run `Build/Ubuntu/nav_bake` after editing the apartment collision geometry, then rerun the checks. The baker uses the full-resolution triangle stream in `assets/room.d3` and needs only C++17. If a new room export changes piece or vertex counts, update the fixture checks in `tests/room_fixture.hpp` to match.

To test a new grid without changing the shipped file, run these commands from the game directory.

```sh
g++ -std=c++17 -O3 -ffp-contract=off tools/navigation/bake.cpp -o /tmp/hr-bake
/tmp/hr-bake /tmp/candidate.nav
/tmp/hr-bake --check /tmp/candidate.nav
```

## Geometry and damage

The 189 × 109 × 80 grid has 4 cm cells and a lower corner at (−1.40, −1.55, −0.10) metres. A triangle intersects a cell when the separating-axis test finds no gap. Touching walls and thin panels therefore block flight. Each column also records upward surfaces at the centre of the cell, including their original heights. Opposing faces of the same piece seal the interior of a slab. Independent blockers in a shared cell retain separate records so removing a chair cannot clear a nearby wall.

The header and record layout live in `src/navgrid.hpp`. Version 1 uses a 48-byte header and 12-byte records sorted by cell and piece ID. The loader checks the room layout fingerprint and record checksum. The fingerprint includes piece bounds, group, flags and index count. Edits inside unchanged bounds can escape that quick check, so run the full bake comparison after any geometry change.

Runtime occupancy uses 55 layers indoors and up to 64 for flights above the roof. The existing bake includes those cells. Breaking a panel refreshes the clear columns through the slab. Player and hunter movement use the same stepped perimeter. Run the `review` test alongside `navigation` to exercise the kitchen roof edge, the narrow opening and the route back indoors.

## Scope of the checks

The baker tests coordinate boundaries, slab cavities, overlap and flood connectivity near all nine player spawns and forty monster homes. The solver tests trace all 72 directed flight routes and 42 floor routes, including the raised kitchen threshold. They also cover a desk too high to step onto and the loss and restoration of individual and overlapping blockers.

These tests verify planned cell paths. A narrow opening can disappear at 4 cm resolution. The movement code still needs to check the actual body against the mesh as it follows a path.
