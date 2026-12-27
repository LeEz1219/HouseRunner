#!/bin/sh
# A relative --capture belongs in the caller's folder, not beside the game.
set -eu
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir -p "$root/my shots" "$root/config"
cd -- "$root/my shots"
shoot() {
  XDG_CONFIG_HOME="$root/config" timeout 50 "$game" --play --quality performance --size 320x180 --capture "$1" >/dev/null
}
game=$1
name="capture-test-$$.ppm"
shoot "$name"
shoot "$root/absolute.ppm"
if [ -e "$(dirname -- "$game")/$name" ]; then
  rm -f -- "$(dirname -- "$game")/$name"
  echo "FAIL: relative capture was written beside the game" >&2; exit 1
fi
for shot in "$name" "$root/absolute.ppm"; do
  [ "$(wc -c < "$shot")" -eq $((15 + 320*180*3)) ] || { echo "FAIL: bad capture $shot" >&2; exit 1; }
done
echo "PASS: relative and absolute capture paths"
