#!/bin/sh
# Start in the asset directory, including when called from outside it.
set -eu
cd -- "$(dirname -- "$0")"
rebuild=false
if [ ! -f assets/room.d3 ]; then python3 tools/unpack_room.py; fi

if [ -f ./HouseRunner ]; then
    if [ ! -x ./HouseRunner ]; then chmod +x ./HouseRunner; fi
    if command -v ldd >/dev/null 2>&1; then
        if ! deps=$(LC_ALL=C ldd ./HouseRunner 2>&1); then rebuild=true; fi
        case "$deps" in
            *"libSDL2-2.0.so.0 => not found"*|*"libGL.so.1 => not found"*)
                printf '%s\n' "$deps" >&2
                echo "Missing native libraries. On Ubuntu run: sudo apt install libsdl2-2.0-0 libgl1" >&2
                exit 1 ;;
            *"not found"*) rebuild=true ;;
        esac
    fi
else
    rebuild=true
fi

if [ "$rebuild" = true ]; then
    echo "The bundled HouseRunner executable is absent or incompatible. Building from source." >&2
    if ! command -v make >/dev/null 2>&1 || ! command -v "${CXX:-g++}" >/dev/null 2>&1; then
        echo "On Ubuntu install build tools with: sudo apt install build-essential" >&2
        exit 1
    fi
    make -B -j2 HouseRunner >&2
fi

# The executable reads saved GPU preferences before initializing SDL.
exec ./HouseRunner "$@"
