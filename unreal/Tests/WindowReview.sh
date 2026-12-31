#!/usr/bin/env bash
# Запуск из unreal/. UE не требуется. Рендер с CLIPS=1 требует bpy, Pillow и ffmpeg.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/WindowCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/window-runs.csv" "$w/"
sed '/^#include/d' "$src/PosadkaChapterSound.cpp" > "$w/ChapterAudio.inl"
"${cc[@]}" Tests/ChapterAudio.cpp "$src/PosadkaMaster.cpp" -o "$w/ChapterAudio"
"$w/ChapterAudio"
bash Tests/StarletWorld.sh "$w" --window
bash Tests/DawnDirections.sh "$w" Window
for name in Set Lines Cast Paths Sound; do
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Window$name.cpp" -o "$w/Window$name"
    "$w/Window$name" "${args[@]}" > "$w/window-${name,,}.csv"
done
cmp "$w/window-lines.csv" Docs/Handoff/Window/window-lines.csv
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/WindowRoad.py "$data" "$w"
    cmp "$w/PosadkaWindowRoad.h" "$src/PosadkaWindowRoad.h"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/WindowExport.cpp "$src/PosadkaMaster.cpp" -o "$q/WindowExport"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --window)
    "$q/WindowExport" "$data" "$utug" "$q" 2 -1 > "$q/second-cuts.csv"
    "${view[@]}" 2 --times 3 9 19.5 30
    for i in 3.00 9.00 19.50 30.00;do cp "$q/t$i.jpg" "$q/other$i.jpg";done
    "$q/WindowExport" "$data" "$utug" "$q" 3 -1 > "$q/window-cuts.csv"
    "${view[@]}" 3 --times 1 3 9 12.5 19.5 30 37.5 39.5
    "${view[@]}" 3 --sequence
    python3 -B Tests/WindowClip.py "$q" "$w"
fi
