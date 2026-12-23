#!/bin/bash
# Native arm64 build. Resources are staged before the local ad hoc signature.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $(uname -s) != Darwin || $(uname -m) != arm64 ]]; then
    echo "Open Terminal on an Apple silicon Mac without Rosetta." >&2
    exit 1
fi
cmake -S . -B Build/Apple -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build Build/Apple --target HouseRunner --parallel 4
echo "Ready. Run open Build/Apple/HouseRunner.app"
