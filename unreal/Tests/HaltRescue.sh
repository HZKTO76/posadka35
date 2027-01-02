#!/usr/bin/env bash
# Из unreal/. VIEWS=1 для роликов Blender 4.3 с оригинальными шумами №79.
set -euo pipefail
data=${1:?Content/PosadkaData}
out=${2:?Saved/HaltRescue}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG)
for part in Call Steps Clearance Door Sound; do
    "${cc[@]}" -I"$src" "Tests/Halt$part.cpp" -o "$out/Halt$part"
    args=("$data" "$utug")
    if [[ $part == Sound || $part == Door ]]; then args=(); fi
    "$out/Halt$part" "${args[@]}" > "$out/halt-${part,,}.csv"
done
"${cc[@]}" -I"$src" Tests/HaltExport.cpp -o "$out/HaltExport"
for plan in 1 2 3 4 5 6; do
    "$out/HaltExport" "$data" "$utug" "$out" "$plan" --cuts > "$out/plan$plan.csv"
done
export PYTHONPATH="Tests:../tools/unreal:Content/Python:${PYTHONPATH:-}"
python3 -B - "$out" <<'PY'
import sys
from pathlib import Path
from HaltFrames import read
shots = set.union(*(read(Path(sys.argv[1]), i) for i in range(1, 7)))
assert shots == set(range(715, 731)) | {1791, 1792, 1793}
print("HaltRescue: 30240 ticks, 19 shots")
PY
if [[ ${VIEWS:-0} == 1 ]]; then
    old=$(mktemp -d "$out/base.XXXXXXXX")
    base=82a27b47a7a251d864678d802e5a32db5b21bb7c
    for part in Stage Body Set Props Run Cues Steps Exit Sound; do
        f="PosadkaHalt$part.h"
        git show "$base:unreal/$src/$f" > "$old/$f"
    done
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltExitView.cpp -o "$out/before"
    "${cc[@]}" -I"$src" Tests/HaltExitView.cpp -o "$out/after"
    "${cc[@]}" -I"$src" Tests/HaltCallView.cpp -o "$out/HaltCallView"
    "$out/HaltCall" --signal | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
        -c:a aac -b:a 48k -movflags +faststart "$out/Signal.m4a"
    "$out/HaltSound" --steps > "$out/steps.pcm"
    "${BPY:-python3}" -B Tests/HaltCallView.py "$out/HaltCallView" "$data" "$utug" "$out/HaltCall.jpg"
    show=("${BPY:-python3}" -B Tests/HaltExitView.py)
    for version in before after; do
        "${show[@]}" track "$out/$version" "$data" "$utug" "$out/$version.mp4" --door --samples 3
    done
    "${show[@]}" compare "$out/before.mp4" "$out/after.mp4" "$out/HaltExit.mp4" --pcm "$out/steps.pcm" --door
    "${show[@]}" track "$out/after" "$data" "$utug" "$out/story.mp4" --cuts --samples 3 --door
    "${show[@]}" film "$out/story.mp4" "$out/steps.pcm" "$out/plan1.csv" "$out/Scene.mp4" --door
fi
