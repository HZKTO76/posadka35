#!/usr/bin/env bash
# Из unreal/ с подготовленными P35H и P35G. Python 3, NumPy, Pillow, DejaVu Sans.
set -euo pipefail
out=${1:?bash Tests/FaceStage/Moment.sh results [PosadkaData [UtugData [WardrobeData]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
src=Source/Posadka35
base=83ed13f35d0a78d9418f438e3ef480ce263bfe84
mkdir -p "$out/before"
for file in PosadkaHero.cpp PosadkaPlant.h PosadkaLocomotion.h; do
    git show "$base:unreal/$src/$file" > "$out/before/$file"
done
for version in before after; do
    flags=${FLAGS:--O1 -pipe}
    cpp="$src/PosadkaHero.cpp"
    if [[ $version == before ]]; then
        cpp="$out/before/PosadkaHero.cpp"
        flags="$flags -DP35_BEFORE_MOMENT"
    fi
    export P35_HERO_CPP="$cpp" P35_MOMENT_MESH="$out/$version.bin"
    if ! FLAGS="$flags" bash Tests/FaceStage/run.sh "$data/runtime/hero.rig" "$utug/runtime/utug.rig" \
        "$data/runtime/hero.gait" "$out/$version" "${@:4}" > "$out/$version.log" 2>&1; then
        tail -40 "$out/$version.log" >&2
        exit 1
    fi
    {
        echo 'actor,hz,beat,frames,probes,start_cm,entry_cm,max_step_cm,max_drift_cm,penetration_cm'
        sed -n 's/^moment,//p' "$out/$version.log"
    } > "$out/$version.csv"
done
python3 -B Tests/FaceStage/Moment.py "$out"
