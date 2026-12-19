# MSYS2 UCRT64 or cross-compile on Ubuntu. Run make -f windows.mk.
ifeq ($(OS),Windows_NT)
WIN_CXX ?= g++
WIN_WINDRES ?= windres
PYTHON ?= python
else
WIN_CXX ?= x86_64-w64-mingw32-g++-posix
WIN_WINDRES ?= x86_64-w64-mingw32-windres
PYTHON ?= python3
endif
SDL2_WIN ?= .build-win/SDL2-2.32.10/x86_64-w64-mingw32
WIN_CXXFLAGS ?= -O3 -DNDEBUG -fno-math-errno
win_objects := $(patsubst src/%.cpp,.build-win/%.o,$(wildcard src/*.cpp)) .build-win/resources.o

.PHONY: windows
windows: HouseRunner.exe

HouseRunner.exe: $(win_objects) $(SDL2_WIN)/lib/libSDL2.a | assets/room.d3
	$(WIN_CXX) $(WIN_CXXFLAGS) -static -s -mwindows $^ \
	  -Wl,--dynamicbase -Wl,--nxcompat -Wl,--high-entropy-va -Wl,--stack,16777216 \
	  -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 \
	  -loleaut32 -lshell32 -lsetupapi -lversion -luuid -o $@

.build-win/%.o: src/%.cpp windows.mk
	@mkdir -p .build-win
	$(WIN_CXX) $(CPPFLAGS) $(WIN_CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

.build-win/resources.o: windows/HouseRunner.rc windows/HouseRunner.ico
	@mkdir -p .build-win
	$(WIN_WINDRES) -I windows $< -O coff -o $@

assets/room.d3: assets/room.zip tools/unpack_room.py
	$(PYTHON) tools/unpack_room.py

$(SDL2_WIN)/lib/libSDL2.a:
	$(PYTHON) tools/windows_sdl.py

-include $(win_objects:.o=.d)
