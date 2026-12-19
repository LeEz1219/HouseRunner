# HouseRunnerV0.1.0

Fly through a furnished apartment at miniature scale. Break a tabletop, climb the walls and slip past hunters that can track your last move from another room. Explore freely or survive the night with 33 heroes across eight classes.

![The Director tracks an encounter underneath the furniture](docs/Director.jpg)

Both modes include sudden close-ups, flashes and sharp sounds. **Controls & audio** lets you mute the jump scare effects separately. The visuals remain.

## Build from source

* Ubuntu x86-64 • Install `build-essential python3 libsdl2-2.0-0 libgl1`, then run `sh run.sh`.
* Windows x64 • In MSYS2 UCRT64 install `make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python`, then run `make -f windows.mk -j4` and open **HouseRunner.exe**.
* Apple silicon • With Xcode command line tools, CMake and Python 3, run `bash build-mac.sh`, then `open build-mac/HouseRunner.app`.

The build restores the apartment from the verified mesh in `assets/room.zip`. Keep the folders together. The Windows and macOS builds fetch a pinned SDL2 release on first use.

See [play instructions](PLAY.txt) and [build status](https://github.com/LeEz1219/HouseRunner/actions).
