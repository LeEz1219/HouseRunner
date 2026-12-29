# HouseRunner v0.9.0 · UE5 Rebuild

**Windows 64-bit · Unreal Engine 5.9.0 · Development build**

The [v0.9.0 release](https://github.com/LeEz1219/HouseRunner/releases/tag/v0.9.0) includes the Windows Development build and checksum. Ubuntu and macOS support is in development. Neither platform has a verified game package.

[Play on Windows](#play-on-windows) · [Player guide](UE5/PLAYER_GUIDE.md) · [Build from source](UE5/README.md) · [Release notes](RELEASE.md) · [Verification](UE5/VERIFICATION.md) · [Wiki](https://github.com/LeEz1219/HouseRunner/wiki)

A coffee table is a launch pad when you're only a few millimetres tall. Fly between the plant shelves, grip a wall to evade a hunter or break through a piece of furniture to open a shortcut.

![The apartment from above the table, with shelves, wall prints and the sectional](docs/ue5/apartment.png)

*Apartment map in the UE 5.9.0 editor. All four views on this page are 1280 × 800 editor captures with reduced rendering settings. Full High gameplay was not captured on the 4 GB GPU.*

## Play on Windows

1. If you have the Windows package, extract the entire folder to a writable location. Run the **top-level `HouseRunner.exe`**. Keep `Engine`, `HouseRunner`, the packaged containers and the loose `HouseRunner/Content/RunnerData` files together. If you have source, follow the [UE5 build instructions](UE5/README.md).
2. Use a DX12 / Shader Model 6 capable system. The package omits the UE prerequisite installer. A new profile starts on **Balanced**. Choose **Graphics → Detail preset → Performance** on a 4 GB GPU. **F3** shows the preset, output size and recent frame rate.
3. Pick a hero with **Left / Right**, choose a mode with **Up / Down** and press **Enter**. Move with **WASD**, look with the mouse, sprint with **Shift** and grip walls with **E**. Double-tap **Space** and hold the second press to fly. Add **Left Ctrl** to hover.
4. Hold and release **left mouse** to fire. Try **right mouse** for a secondary attack, **X** for your ultimate and **middle mouse** for a class skill. **P** pauses. Open **C** for the roster and **M** for the map.

**Content advisory** — The apartment includes pin-up illustrations and lingerie. Both modes include sudden close-ups, flashes and loud scares. Lower **Controls & audio → Jump scares** before play. Muting that channel leaves the visual effects active.

## Two ways to play

* **Exploration** gives you unlimited flight, nine travel points and room repairs. Try **M**, then **8** to jump to the kitchen. Break a support, watch what falls and press **T** to restore the apartment.
* **Survival** pits you against **10, 25 or 40 hunters**. Fuel runs down, daylight fades and fallen hunters can return at dawn. Travel, manual respawn and repair are locked. Keep the standard clock, speed, body and hitbox for a ranked run. [See record rules and controls](UE5/PLAYER_GUIDE.md).
* Choose from **33 heroes in eight classes**. Press **G** at the title or pause screen to inspect the **40 wildlife species**. **Tab** opens the **30 scare previews**.

## Inside the apartment

The rebuild uses a native Unreal level, a swept movement sphere, destructible supports, Chaos fragments and spatial audio. The sectional carries two new five-piece lingerie sets. Each is attached to its supports and hides when they break. The apartment also has two dining-chair garments and **25 pin-up posters across 24 locations**.

| Garnet on the left cushion | Pearl over the folded blue fabric |
|---|---|
| ![Black balconette, red lace belt, tanga and stockings on the sectional](docs/ue5/garnet.png) | ![Ivory and blush set with a fan lace belt and stockings on the chaise](docs/ue5/pearl.png) |

![Marina, Sun Hat and Emerald pin-up prints by the plant corner](docs/ue5/corner.png)

*Marina, Sun Hat and Emerald. These editor views show the saved artwork and garment placement. In-game lighting and the player camera differ.*

[Art and materials](UE5/ArtDirection.md) · [Character rigs](UE5/Characters.md) · [Collision and fracture](UE5/Physics.md) · [Blender sources](UE5/BlendSources.md)

## Build status

Start with [UE5/HouseRunner.uproject](UE5/HouseRunner.uproject) and **Git LFS**. The apartment, meshes and large runtime banks must be present as real files before opening Unreal. The [Windows build guide](UE5/README.md) covers compilation, cooking and staging. [Verification and hardware limits](UE5/VERIFICATION.md) distinguishes release checks from earlier measurements. High can exceed the memory budget on smaller GPUs.

The [Ubuntu and macOS port guide](UE5/NATIVE_PORTS.md) covers Ubuntu x86-64 with Vulkan and Apple silicon with Metal. The Ubuntu standalone simulation passed with Clang and GCC. Both ports still need native UE builds, packaged launches and hands-on play checks. See the [verification record](UE5/VERIFICATION.md#ubuntu-and-macos-checks) for the limits of each test.

The root `CMakeLists.txt`, `src/`, SDL/OpenGL assets, [numbered guides](06-Build-TheGame-.md) and [legacy platform workflow](.github/workflows/platforms.yml) belong to [v0.2.0](DEVELOPMENT.md). Their packages and tests do not establish v0.9.0 support on any platform.

[Contribute](CONTRIBUTING.md) · [Credits and licenses](NOTICES.md) · [Report a problem](https://github.com/LeEz1219/HouseRunner/issues)
