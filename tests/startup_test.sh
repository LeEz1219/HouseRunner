#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")/.."
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir -p "$root/run here" "$root/config"
ln -s "$PWD/assets" "$PWD/shaders" "$root/run here/"
cp .build/startup_test "$root/run here/HouseRunner"
# Run from an unrelated directory to exercise double-click asset discovery.
cd /
env -u __NV_PRIME_RENDER_OFFLOAD -u __GLX_VENDOR_LIBRARY_NAME -u HR_TEST_STEP \
  XDG_CONFIG_HOME="$root/config" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
  LIBGL_ALWAYS_SOFTWARE=1 timeout 50 "$root/run here/HouseRunner" --size 800x600 --quality performance
