#!/usr/bin/env bash
# Из unreal/. ROAD=1 добавляет P35M и строит схему. По умолчанию полная проверка глав и звука.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/CylinderCheck}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --cylinder
    cp "$profile/cylinder-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/cylinder-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
for part in Cylinder Suite BankYard; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
sed '/^#include/d' "$src/PosadkaCylinderCar.cpp" > "$w/CylinderCar.inl"
"${cc[@]}" Tests/CylinderCar.cpp -o "$w/CylinderCar"
"$w/CylinderCar" | tee "$w/cylinder-car.csv"
cmp "$w/cylinder-car.csv" Docs/Handoff/Cylinder/cylinder-car.csv
for part in Profiles Drive Lines Sound; do
    "${cc[@]}" "Tests/Cylinder$part.cpp" -o "$w/Cylinder$part"
    "$w/Cylinder$part" > "$w/cylinder-${part,,}.csv"
done
cmp "$w/cylinder-lines.csv" Docs/Handoff/Cylinder/cylinder-lines.csv
cmp "$w/cylinder-profiles.csv" Docs/Handoff/Cylinder/cylinder-profiles.csv
if [[ ${ROAD:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 "${opts[@]}" Tests/TrafficGround.cpp -o "$w/TrafficGround"
    python3 -B Tests/CylinderRoad.py "$data" "$w" --ground "$w/TrafficGround"
    python3 -B Tests/CylinderView.py "$w" "$w"
fi
