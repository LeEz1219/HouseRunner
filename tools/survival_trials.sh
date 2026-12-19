#!/bin/sh
# Rerun the expanded Survival diagnostics. Run from the game root after an Ubuntu CMake build.
set -eu
cd "$(dirname "$0")/.."
out=${1:-Build/Ubuntu/trials}
jobs=${JOBS:-4}
mkdir -p "$out"
case "$(cd "$out" && pwd -P)" in
    "$PWD/docs/lab"|"$PWD/docs/encounters") echo "Choose an output directory outside the saved studies." >&2; exit 1 ;;
esac
run_batch(){
    file=$1
    shift
    printf '%s\n' "Simulating $file" >&2
    ./Build/Ubuntu/HouseRunner --balance "$@" --jobs "$jobs" >"$out/$file.tmp"
    mv "$out/$file.tmp" "$out/$file.csv"
}
# Keep the control comparison and the tuning seeds out of the held-out cohorts.
run_batch medium-paired medium --runs 33 --minutes 30 --seed 31001
run_batch medium medium --runs 99 --minutes 40 --seed 83003 --stride 7919
run_batch hard hard --runs 99 --minutes 30 --seed 83003 --stride 7919
run_batch easy easy --runs 99 --minutes 100 --seed 83003 --stride 7919
run_batch traits-off medium --runs 33 --minutes 40 --seed 83003 --stride 7919 --no-traits
for profile in beginner experienced expert exploit; do
    run_batch "$profile" medium --runs 33 --minutes 40 --seed 83003 --stride 7919 --profile "$profile"
done
run_batch short-cycle medium --runs 33 --minutes 12 --seed 83003 --stride 7919 --cycle 90,30,60
python3 -B tools/survival_report.py "$out/medium-paired.csv" >"$out/paired.md"
python3 -B tools/survival_report.py "$out/medium.csv" "$out/hard.csv" "$out/easy.csv" >"$out/validation.md"
python3 -B tools/survival_report.py "$out/traits-off.csv" "$out/beginner.csv" "$out/experienced.csv" "$out/expert.csv" "$out/exploit.csv" "$out/short-cycle.csv" >"$out/diagnostics.md"
