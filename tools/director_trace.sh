#!/bin/sh
# Build the observation harness without mixing compiler output into the CSV.
set -eu
cd "$(dirname "$0")/.."
cmake -S . -B Build/Ubuntu -DHR_FULL_TESTS=ON >&2
cmake --build Build/Ubuntu --target director_trace --parallel "${JOBS:-4}" >&2
exec Build/Ubuntu/director_trace "$@"
