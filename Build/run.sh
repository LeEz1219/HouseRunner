#!/bin/sh
# Ubuntu launcher. Rebuild only what changed and forward all game options.
set -eu
cd -- "$(dirname -- "$0")/.."
cmake -S . -B Build/Ubuntu -DCMAKE_BUILD_TYPE=Release >&2
cmake --build Build/Ubuntu --target HouseRunner --parallel "${JOBS:-4}" >&2
exec ./Build/Ubuntu/HouseRunner "$@"
