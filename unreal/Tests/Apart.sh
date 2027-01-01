#!/usr/bin/env bash
# Из unreal/. Сначала проверка поз, часов действия и шума, затем сквозной вход.
set -euo pipefail
out=${1:?bash Tests/Apart.sh Saved/Apart [PosadkaData] [utug] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out/scene" "$out/audio"
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for test in ApartPose RestPose ApartLens ApartSound WaveExport; do
    "${CXX:-c++}" "${flags[@]}" "Tests/$test.cpp" -o "$out/$test"
done
"$out/ApartPose" "$data" "$utug" > "$out/apart-pose.csv"
"$out/RestPose" "$data" "$utug" > "$out/rest-pose.csv"
"$out/ApartLens" "$data" "$utug" > "$out/apart-lens.csv"
"$out/ApartSound" "$out/audio" > "$out/apart-sound.csv"
for plan in 8 9 10; do
    for site in 0 1; do
        "$out/WaveExport" "$data" "$utug" "$out/scene" "$plan" 1080 0 "$site" > "$out/end$plan-$site.txt"
    done
done
if [[ ${4:-} != --local ]]; then
    bash Tests/Cross.sh "$out" "$data" "$utug"
fi
