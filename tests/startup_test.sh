#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")/.."
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir -p "$root/run here" "$root/config"
ln -s "$PWD/assets" "$PWD/shaders" "$root/run here/"
cp "$1" "$root/run here/HouseRunner"
# Run from an unrelated directory to exercise double-click asset discovery.
cd /
# Reject malformed numbers before opening a window or touching the profile.
for bad in "--travel 5abc" "--travel 5.5" "--size 1280x720junk" "--seed 12x" "--guide 3,4"; do
  if XDG_CONFIG_HOME="$root/config" SDL_VIDEODRIVER=offscreen timeout 20 \
     "$root/run here/HouseRunner" $bad --play --benchmark 1 --offscreen >/dev/null 2>"$root/reason"; then
    echo "FAIL: accepted $bad" >&2; exit 1
  fi
  grep -q 'Expected a number\|Invalid size' "$root/reason" || { cat "$root/reason" >&2; exit 1; }
done
env -u __NV_PRIME_RENDER_OFFLOAD -u __GLX_VENDOR_LIBRARY_NAME -u HR_TEST_STEP \
  XDG_CONFIG_HOME="$root/config" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
  LIBGL_ALWAYS_SOFTWARE=1 timeout 50 "$root/run here/HouseRunner" --size 800x600 --quality performance
