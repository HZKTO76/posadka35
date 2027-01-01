#!/usr/bin/env bash
# Из unreal/. Не обращается к профилю игрока.
set -euo pipefail
out=${1:?bash Tests/Shore.sh Saved/Shore [PosadkaData] [utug] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out"/{scene,audio}
cc=("${CXX:-c++}" -std=c++20 -O0 -pipe -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for name in ShorePath ShoreSet ShoreSound ShorePose ShoreLens WaveWater WaveLens SummitLines TwoYearsPath; do
    args=()
    case $name in
        ShorePose|ShoreLens|WaveLens) args=("$data" "$utug");;
        ShoreSound) args=("$out/audio");;
    esac
    "${cc[@]}" -O1 "Tests/$name.cpp" -o "$out/$name"
    "$out/$name" "${args[@]}" > "$out/$name.csv"
done
"${cc[@]}" Tests/WaveExport.cpp -o "$out/WaveExport"
for mode in shore quiet echo; do
    "$out/WaveExport" "$data" "$utug" "$out/scene" 6 403 1 "$mode" > "$out/$mode.txt"
done
if [[ ${4:-} != --local ]]; then
    bash Tests/ChapterUnity.sh
    bash Tests/DawnDirections.sh "$out/screen" Summit
    bash Tests/StarletWorld.sh "$out/world" --summit
    bash Tests/Chapters.sh "$out" --extract
    "${cc[@]}" -I"$out" Tests/ChapterMode.cpp -o "$out/ChapterMode"
    profile=$(mktemp -d "$out/profile.XXXXXXXX")
    "$out/ChapterMode" "$profile" --summit
    cp "$profile"/{cross,cross-trip,summit}.csv "$out/"
fi
