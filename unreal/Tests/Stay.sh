#!/usr/bin/env bash
# Из unreal/. Подставить PosadkaData с обеими запечёнными моделями
# или указать отдельно корень с runtime/utug.rig как третий аргумент.
set -euo pipefail
out=${1:?bash Tests/Stay.sh Saved/Stay [PosadkaData] [UtugBake] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out"/{scene,audio}
cc=("${CXX:-c++}" -std=c++20 -pipe -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for name in StayPath StayPhone StaySound StayPose StayLens; do
    args=()
    case "$name" in
        StayPose|StayLens) args=("$data" "$utug");;
        StaySound) args=("$out/audio");;
    esac
    "${cc[@]}" -O2 "Tests/$name.cpp" -o "$out/$name"
    "$out/$name" "${args[@]}" > "$out/$name.csv"
done
"${cc[@]}" -O1 Tests/StayExport.cpp -o "$out/StayExport"
for id in 46 47 48; do
    "$out/StayExport" "$data" "$utug" "$out/scene" "$id" 1080 > "$out/end$id.txt"
done
if [[ ${4:-} != --local ]]; then
    bash Tests/Stairs.sh "$out/stairs" "$data" "$utug" --local
    bash Tests/Bog.sh "$out/bog"
    bash Tests/ChapterTakes.sh Content/PosadkaStory/Voices "$out/takes" Docs/Handoff
fi
