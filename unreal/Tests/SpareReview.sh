#!/usr/bin/env bash
# Из unreal/. Проверка №45, включая старый журнал. Нужны данные обеих моделей P35H.
set -euo pipefail
data=${1:?PosadkaData}
w=${2:?Saved/SpareCheck}
utug=${3:-$data}
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -ISource/Posadka35)
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/spare-runs.csv" "$w/"
sed '/^#include/d' Source/Posadka35/PosadkaChapterSound.cpp > "$w/ChapterAudio.inl"
"${cc[@]}" -I"$w" Tests/ChapterAudio.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/ChapterAudio"
"$w/ChapterAudio"
bash Tests/StarletWorld.sh "$w" --spare
"$w/StarletWorld" --latch > "$w/latch-world.csv"
"$w/StarletWorld" --spot > "$w/spot-world.csv"
bash Tests/DawnDirections.sh "$w" Spare
for name in Set Sound Paths Cast Focus; do
    args=()
    if [[ $name == Cast || $name == Focus ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Spare$name.cpp" -o "$w/Spare$name"
    "$w/Spare$name" "${args[@]}" > "$w/spare-${name,,}.csv"
done
if [[ ${CLIPS:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -pedantic Tests/SpotBrake.cpp -o "$w/SpotBrake"
    "$w/SpotBrake" "$data" "$w" --torp > "$w/spare-brakes.csv"
    "${cc[@]}" Tests/SpareExport.cpp -o "$w/SpareExport"
    "$w/SpareExport" "$data" "$utug" "$w" 1 -1 > "$w/spare-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3 --spare 1)
    "${view[@]}" --times 1 3 5 6.25 7 10 12.5 19.51 20.5 22 28.8 33.7
    for plan in 2 3; do
        "${view[@]:0:${#view[@]}-1}" "$plan" --times 29.66
        cp "$w/t29.66.jpg" "$w/route-$plan.jpg"
    done
    "${view[@]}" --sequence
    python3 -B Tests/SpareClip.py "$w"
fi
