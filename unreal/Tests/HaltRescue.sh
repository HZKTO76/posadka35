#!/usr/bin/env bash
# Из unreal/. LEVER=1 для ручки, RELEASE=1 для отвода руки, ENTRY=1 для подхода, VIEWS=1 для выхода за врачом, PAPER=1 для билета. Blender 4.3 и шумы №79.
set -euo pipefail
data=${1:?Content/PosadkaData}
out=${2:?Saved/HaltRescue}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG)
for part in Call Steps Clearance Door Sound PaperHands Cradle Ticket Return; do
    "${cc[@]}" -I"$src" "Tests/Halt$part.cpp" -o "$out/Halt$part"
    args=("$data" "$utug")
    if [[ $part == Sound || $part == Door || $part == Ticket ]]; then args=(); fi
    "$out/Halt$part" "${args[@]}" > "$out/halt-${part,,}.csv"
done
"$out/HaltCradle" "$data" "$utug" --pass > "$out/pass.csv"
"$out/HaltCradle" "$data" "$utug" --taps > "$out/halt-taps.csv"
"$out/HaltCradle" "$data" "$utug" --withdraw > "$out/withdraw.csv"
"$out/HaltCradle" "$data" "$utug" --lever > "$out/lever.csv"
"${cc[@]}" -I"$src" Tests/HaltExport.cpp -o "$out/HaltExport"
for plan in 1 2 3 4 5 6; do
    "$out/HaltExport" "$data" "$utug" "$out" "$plan" --cuts > "$out/plan$plan.csv"
done
export PYTHONPATH="Tests:../tools/unreal:Content/Python:${PYTHONPATH:-}"
python3 -B - "$out" <<'PY'
import sys
from pathlib import Path
from HaltFrames import ALL_SHOTS, read
shots = set.union(*(read(Path(sys.argv[1]), i) for i in range(1, 7)))
assert shots == ALL_SHOTS
print(f"HaltRescue: 30240 ticks, {len(shots)} shots")
PY
if [[ ${ENTRY:-0} == 1 ]]; then
    old=$(mktemp -d "$out/entry.XXXXXXXX")
    base=6e14e012b4e9aed5acf47868e9aa2ebb873e6540
    for part in Stage Paper; do
        f="PosadkaHalt$part.h"
        git show "$base:unreal/$src/$f" > "$old/$f"
    done
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltCradle.cpp -DP35_CRADLE_BASELINE -o "$old/base"
    "$old/base" "$data" "$utug" > "$out/cradle-before.csv"
    "$old/base" "$data" "$utug" --taps > "$out/taps-before.csv"
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltExitView.cpp -o "$out/pre"
    "${cc[@]}" -I"$src" Tests/HaltExitView.cpp -o "$out/post"
    show=("${BPY:-python3}" -B Tests/HaltExitView.py)
    for version in pre post; do
        "${show[@]}" track "$out/$version" "$data" "$utug" "$out/$version.mp4" --entry --samples 12
        "${show[@]}" track "$out/$version" "$data" "$utug" "$out/$version.jpg" --entry --samples 6 --tick 344 --cuts
    done
    "${show[@]}" compare "$out/pre.mp4" "$out/post.mp4" "$out/Bed.mp4" --entry
    ffmpeg -loglevel error -y -ss 0.8 -i "$out/Bed.mp4" -frames:v 1 -q:v 2 "$out/Bed.jpg"
    ffmpeg -v error -y -i "$out/pre.jpg" -i "$out/post.jpg" \
        -filter_complex "hstack=inputs=2,pad=iw:ih+72:0:36:0x101c28,drawbox=x=535:y=36:w=2:h=224:c=0x101c28:t=fill,drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0xffc589:x=16:y=8:text='До',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0x78e1c5:x=552:y=8:text='После',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=16:y=h-26:text='№79   /   У койки Антона    ·    Камера 715    ·    2,87 с',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0xbad1df:x=w-tw-16:y=h-26:text='Blender 4.3 Cycles вне UE'" \
        -frames:v 1 -q:v 2 "$out/Shot.jpg"
fi
if [[ ${RELEASE:-0} == 1 ]]; then
    old=$(mktemp -d "$out/release.XXXXXXXX")
    base=18736ae0de7984e45735be4236ae7b2c706d657f
    for part in Stage Exit Paper; do
        f="PosadkaHalt$part.h"
        git show "$base:unreal/$src/$f" > "$old/$f"
    done
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltCradle.cpp -DP35_CRADLE_BASELINE -o "$old/base"
    "$old/base" "$data" "$utug" --withdraw > "$out/withdraw-before.csv"
    # StarletCast включает общую постановку по относительному пути.
    # При сравнении обе цепочки включений должны видеть одну версию №79.
    sed 's|../Source/Posadka35/||g' Tests/StarletCast.h > "$old/StarletCast.h"
    cp "$src/PosadkaStarletStage.h" Tests/HaltSteps.cpp "$old/"
    "${cc[@]}" -I"$old" -I"$src" -ITests "$old/HaltSteps.cpp" -DP35_CRADLE_BASELINE -o "$old/steps"
    "$old/steps" "$data" "$utug" > "$out/steps-before.csv"
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltExitView.cpp -o "$out/release-pre"
    "${cc[@]}" -I"$src" Tests/HaltExitView.cpp -o "$out/release-post"
    show=("${BPY:-python3}" -B Tests/HaltExitView.py)
    for version in pre post; do
        "${show[@]}" track "$out/release-$version" "$data" "$utug" "$out/release-$version.mp4" --release --samples 8
        "${show[@]}" track "$out/release-$version" "$data" "$utug" "$out/release-$version.jpg" --release --samples 7 --tick 436 --cuts
    done
    "${show[@]}" compare "$out/release-pre.mp4" "$out/release-post.mp4" "$out/Release.mp4" --release
    ffmpeg -loglevel error -y -ss 1.3 -i "$out/Release.mp4" -frames:v 1 -q:v 2 "$out/Release.jpg"
    ffmpeg -v error -y -i "$out/release-pre.jpg" -i "$out/release-post.jpg" \
        -filter_complex "hstack=inputs=2,pad=iw:ih+72:0:36:0x101c28,drawbox=x=535:y=36:w=2:h=224:c=0x101c28:t=fill,drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0xffc589:x=16:y=8:text='До',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0x78e1c5:x=552:y=8:text='После',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=16:y=h-26:text='№79   /   Я за врачом    ·    Камера 721    ·    3,63 с',drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0xbad1df:x=w-tw-16:y=h-26:text='Blender 4.3 Cycles вне UE'" \
        -frames:v 1 -q:v 2 "$out/Reply.jpg"
fi
if [[ ${LEVER:-0} == 1 ]]; then
    old=$(mktemp -d "$out/lever.XXXXXXXX")
    base=1da154f4e6c8ca3cd7b836676abc48a9304243e7
    for part in Stage Exit; do
        f="PosadkaHalt$part.h"
        git show "$base:unreal/$src/$f" > "$old/$f"
    done
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltCradle.cpp -DP35_CRADLE_BASELINE -o "$old/check"
    "$old/check" "$data" "$utug" --lever > "$out/lever-before.csv"
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltExitView.cpp -o "$out/lever-pre"
    "${cc[@]}" -I"$src" Tests/HaltExitView.cpp -o "$out/lever-post"
    "$out/HaltSound" --steps > "$out/steps.pcm"
    show=("${BPY:-python3}" -B Tests/HaltExitView.py)
    for version in pre post; do
        "${show[@]}" track "$out/lever-$version" "$data" "$utug" "$out/lever-$version.mp4" --lever --samples 5
    done
    "${show[@]}" compare "$out/lever-pre.mp4" "$out/lever-post.mp4" "$out/Lever.mp4" --lever --pcm "$out/steps.pcm"
    ffmpeg -loglevel error -y -ss 0.73 -i "$out/Lever.mp4" -frames:v 1 -q:v 2 "$out/Lever.jpg"
fi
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
if [[ ${PAPER:-0} == 1 ]]; then
    old=$(mktemp -d "$out/paper.XXXXXXXX")
    base=1420c4f4d382dd0b9608dec0c9057a916ec2dad4
    for part in Stage Body Set Props Run Sound; do
        f="PosadkaHalt$part.h"
        git show "$base:unreal/$src/$f" > "$old/$f"
    done
    "${cc[@]}" -I"$old" -I"$src" Tests/HaltExitView.cpp -o "$out/previous"
    "${cc[@]}" -I"$src" Tests/HaltExitView.cpp -o "$out/current"
    "$out/HaltSound" --ticket > "$out/ticket.pcm"
    show=("${BPY:-python3}" -B Tests/HaltExitView.py)
    for version in previous current; do
        "${show[@]}" track "$out/$version" "$data" "$utug" "$out/$version.mp4" --paper --samples 3
    done
    "${show[@]}" compare "$out/previous.mp4" "$out/current.mp4" "$out/Transfer.mp4" --pcm "$out/ticket.pcm" --paper
    "${show[@]}" track "$out/current" "$data" "$utug" "$out/pass.mp4" --cuts --samples 3 --paper
    "${show[@]}" film "$out/pass.mp4" "$out/ticket.pcm" "$out/plan1.csv" "$out/Pass.mp4" --paper
    ffmpeg -v error -y -i "$out/Pass.mp4" -vf "select='eq(n,19)'" -frames:v 1 -q:v 3 "$out/Pass.jpg"
fi
