#!/usr/bin/env bash
# Из unreal/ с подготовленными героями. Не переключает рабочую копию.
set -euo pipefail
out=${1:?bash Tests/FaceStage/Release.sh results [PosadkaData [UtugData [WardrobeData]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
src=Source/Posadka35
base=8574b9366ffc761108fcceab44712c20eb645c91
mkdir -p "$out"
git show "$base:unreal/$src/PosadkaHero.cpp" > "$out/base.cpp"
rigs=("$data/runtime/hero.rig" "$utug/runtime/utug.rig" "$data/runtime/hero.gait")
for version in before after; do
    flags=${FLAGS:--O1 -pipe}
    cpp="$src/PosadkaHero.cpp"
    if [[ $version == before ]]; then
        flags="$flags -DP35_BEFORE_RELEASE"
        cpp="$out/base.cpp"
    fi
    P35_HERO_CPP="$cpp" FLAGS="$flags" bash Tests/FaceStage/run.sh \
        "${rigs[@]}" "$out/$version" "${@:4}"
    P35_RELEASE_CSV=1 "$out/$version/stage" "${rigs[@]}" > "$out/$version.csv"
done
python3 -B Tests/FaceStage/Release.py "$out" > "$out/summary.csv"
wc -l "$out/summary.csv"
