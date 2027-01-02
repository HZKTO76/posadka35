#!/usr/bin/env bash
# Из unreal/. Проверка №44, включая старый журнал. Нужны данные обеих моделей P35H.
set -euo pipefail
data=${1:?PosadkaData}
w=${2:?Saved/LatchCheck}
utug=${3:-$data}
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -ISource/Posadka35)
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/latch-runs.csv" "$w/"
sed '/^#include/d' Source/Posadka35/PosadkaChapterSound.cpp > "$w/ChapterAudio.inl"
"${cc[@]}" -I"$w" Tests/ChapterAudio.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/ChapterAudio"
"$w/ChapterAudio"
"${cc[@]}" Tests/LatchVoice.cpp -o "$w/LatchVoice"
"$w/LatchVoice"
if [[ -n ${P35_LATCH_VOICES:-} ]]; then
    "$w/LatchVoice" "$P35_LATCH_VOICES" "$w/voices.s16"
fi
bash Tests/StarletWorld.sh "$w" --latch
"$w/StarletWorld" --wall > "$w/wall-world.csv"
bash Tests/DawnDirections.sh "$w" Latch
for name in Set Sound Paths Cast; do
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Latch$name.cpp" -o "$w/Latch$name"
    "$w/Latch$name" "${args[@]}" > "$w/latch-${name,,}.csv"
done
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/LatchExport.cpp -o "$w/LatchExport"
    "$w/LatchExport" "$data" "$utug" "$w" 1 -1 > "$w/latch-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3 --latch 1)
    "${view[@]}" --times 1 3 5 7 9.667 12 14 17.96 19.3 22.5 23.4
    "${view[@]}" --sequence
    python3 -B Tests/LatchClip.py "$w"
fi
