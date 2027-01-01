#!/usr/bin/env bash
# Из unreal/. CSV, звук и общий прогон развязки вне UE.
set -euo pipefail
out=${1:?bash Tests/Bog.sh Saved/Bog [--local]}
mkdir -p "$out"/{scene,audio}
cc=("${CXX:-c++}" -std=c++20 -pipe -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for name in BogPath BogSet BogDesk BogSound BogMonitor SummitLines TwoYearsPath ShorePath; do
    args=()
    if [[ "$name" == BogSound ]]; then args=("$out/audio"); fi
    "${cc[@]}" -O1 "Tests/$name.cpp" -o "$out/$name"
    "$out/$name" "${args[@]}" > "$out/$name.csv"
done
"${cc[@]}" -O0 Tests/BogExport.cpp -o "$out/BogExport"
for id in 41 42 43 44; do
    "$out/BogExport" "$out/scene" "$id" 720 > "$out/end$id.txt"
done
if [[ ${2:-} != --local ]]; then
    bash Tests/ChapterUnity.sh
    bash Tests/DawnDirections.sh "$out/screen" Summit
    bash Tests/StarletWorld.sh "$out/world" --summit
    bash Tests/Chapters.sh "$out" --extract
    "${cc[@]}" -O0 -I"$out" Tests/ChapterMode.cpp -o "$out/ChapterMode"
    profile=$(mktemp -d "$out/profile.XXXXXXXX")
    "$out/ChapterMode" "$profile" --summit
    cp "$profile"/{cross,cross-trip,summit}.csv "$out/"
fi
