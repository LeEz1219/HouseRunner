#!/bin/bash
# Native arm64 build. Resources are staged before the local ad hoc signature.
set -euo pipefail
cd "$(dirname "$0")"
if [[ $(uname -s) != Darwin || $(uname -m) != arm64 ]]; then
    echo "Open Terminal on an Apple silicon Mac without Rosetta." >&2
    exit 1
fi
python3 tools/unpack_room.py
cmake -S macos -B build-mac -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build-mac --target HouseRunner --parallel 4
app=build-mac/HouseRunner.app
resources="$app/Contents/Resources"
mkdir -p "$resources"
for folder in assets shaders fonts; do
  mkdir -p "$resources/$folder"
  rsync -a --delete --exclude='room.zip' --exclude='room.d3.tmp*' --exclude='.DS_Store' "$folder/" "$resources/$folder/"
done
cp SDL2-LICENSE.txt "$resources/"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
lipo -verify_arch arm64 "$app/Contents/MacOS/HouseRunner"
echo "Ready. Run open build-mac/HouseRunner.app"
