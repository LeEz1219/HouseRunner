#!/bin/sh
# Run from the root of a compiled game. Use this same file in either version.
set -eu
src=$(CDPATH='' cd "$(dirname "$0")" && pwd)
test -f .build/fauna.o || { echo "Run make in the game directory first." >&2; exit 1; }
build_trace(){
    set --
    for file in src/*.cpp; do
        name=${file#src/}
        [ "$name" = main.cpp ] || set -- "$@" ".build/${name%.cpp}.o"
    done
    "${CXX:-g++}" -std=c++17 -O3 -DNDEBUG -fno-math-errno -Itests -pthread \
        "$src/director_trace.cpp" "$@" -l:libGL.so.1 -l:libSDL2-2.0.so.0 -o .build/director_trace
}
build_trace
exec .build/director_trace "$@"
