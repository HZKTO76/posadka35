#!/usr/bin/env bash
# Из unreal/. Сначала проверка поз, часов действия и шума, затем сквозной вход.
set -euo pipefail
out=${1:?bash Tests/Stairs.sh Saved/Stairs [PosadkaData] [utug] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out/scene" "$out/audio"
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for part in Pose Contacts Captain Sound Export; do
    "${CXX:-c++}" "${flags[@]}" "Tests/Stairs$part.cpp" -o "$out/Stairs$part"
done
"$out/StairsPose" "$data" "$utug" > "$out/stairs-pose.csv"
"$out/StairsContacts" "$data" "$utug" > "$out/stairs-contacts.csv"
"$out/StairsCaptain" "$data" > "$out/stairs-captain.csv"
"$out/StairsSound" "$out/audio" > "$out/stairs-sound.csv"
for plan in 1 2 3; do
    # На такте 1080 во всех трёх исходах уже показан бокс.
    "$out/StairsExport" "$data" "$utug" "$out/scene" "$plan" 1079 > "$out/end$plan.txt"
done
if [[ ${4:-} != --local ]]; then
    bash Tests/Cross.sh "$out" "$data" "$utug"
fi
