# Optional shortcut from the repository root. CMake owns the build rules.
ifeq ($(OS),Windows_NT)
options := -G Ninja
else
options := -DCMAKE_TOOLCHAIN_FILE=Build/mingw64.cmake
endif
.PHONY: windows
windows:
	cmake -S . -B Build/Windows -DCMAKE_BUILD_TYPE=Release $(options)
	cmake --build Build/Windows --parallel $(or $(JOBS),4)
