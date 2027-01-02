#!/usr/bin/env bash
# Запуск из unreal/. UE не требуется. Рендер с CLIPS=1 требует bpy, Pillow и ffmpeg.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/ContractCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/contract-runs.csv" "$w/"
sed '/^#include/d' "$src/PosadkaChapterSound.cpp" > "$w/ChapterAudio.inl"
"${cc[@]}" Tests/ChapterAudio.cpp "$src/PosadkaMaster.cpp" -o "$w/ChapterAudio"
"$w/ChapterAudio"
bash Tests/StarletWorld.sh "$w" --contract
bash Tests/DawnDirections.sh "$w" Contract
for name in Set Lines Cast Focus Paths Sound; do
    args=()
    if [[ $name == Cast || $name == Focus ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Contract$name.cpp" -o "$w/Contract$name"
    "$w/Contract$name" "${args[@]}" > "$w/contract-${name,,}.csv"
done
cmp "$w/contract-lines.csv" Docs/Handoff/Contract/contract-lines.csv
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/ContractExport.cpp "$src/PosadkaMaster.cpp" -o "$q/ContractExport"
    "$q/ContractExport" "$data" "$utug" "$q" 3 -1 > "$q/contract-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --contract)
    "${view[@]}" 2 --times 1 22.5 31.5 35.5; for i in 1.00 22.50 31.50 35.50;do cp "$q/t$i.jpg" "$q/solo$i.jpg";done
    "${view[@]}" 3 --times 1 3 7.5 9.5 12 16.5 22.5 25 31.5 33.5 35.5 39.5
    "${view[@]}" 3 --sequence
    python3 -B Tests/ContractClip.py "$q" "$w"
fi
