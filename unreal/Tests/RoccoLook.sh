#!/usr/bin/env bash
# Из unreal/. VIEWS=1 для Blender 4.3 с FFmpeg и шрифтом DejaVu Sans.
set -euo pipefail
data=${1:?Content/PosadkaData}
out=${2:?Saved/RoccoLook}
src=Source/Posadka35
mkdir -p "$out"
base=$(mktemp -d "$out/base.XXXXXXXX")
for part in Run Stage DogPose Dog Scene; do
    file="PosadkaRocco$part.h"
    git show "1f25f2a0e3f0b84464090db53373b7d36a72ae6b:unreal/$src/$file" >"$base/$file"
done
cc=("${CXX:-c++}" -std=c++20 -pipe -O1 -UNDEBUG -Wall -Wextra -Wshadow -Werror -pedantic)
for side in before after; do
    opts=()
    if [[ $side == before ]]; then opts=(-DP35_BEFORE_ROCCO -I"$base");fi
    "${cc[@]}" "${opts[@]}" -I"$src" Tests/RoccoContinuity.cpp -o "$out/test-$side"
    "$out/test-$side" > "$out/$side.csv"
    if [[ ${VIEWS:-0} == 1 ]]; then
        "${cc[@]}" "${opts[@]}" -I"$src" Tests/RoccoLookView.cpp -o "$out/$side"
    fi
done
"${cc[@]}" -I"$src" Tests/RoccoPaws.cpp -o "$out/paws-test"
"$out/paws-test" > "$out/paws.csv"
if [[ ${VIEWS:-0} == 1 ]]; then
    export PYTHONPATH="Tests:../tools/unreal:Content/Python:${PYTHONPATH:-}"
    "${BPY:-python3}" -B Tests/RoccoLookView.py "$data" "$out"
fi
