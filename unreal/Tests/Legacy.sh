#!/usr/bin/env bash
# №93. Сценарий, движение, сетки, фоны и прохождение. Из unreal/.
set -euo pipefail
out=${1:?bash Tests/Legacy.sh Saved/Legacy [PosadkaData] [--local]}
data=${2:-Content/PosadkaData}
mkdir -p "$out/car" "$out/scene"
src=Source/Posadka35
cc=("${CXX:-c++}" -std=c++20 -O1 -pipe -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -I"$src")
for test in LegacyPath LegacyKeys LegacyMotion LegacySound LegacyExport TapePath TwoYearsPath ShorePath SummitLines; do
    "${cc[@]}" "Tests/$test.cpp" -o "$out/$test"
    case "$test" in
        LegacyExport) "$out/$test" "$out/scene" > "$out/legacy-geom.csv";;
        LegacySound) "$out/$test" "$out/legacy52.raw" > "$out/$test.csv";;
        *) "$out/$test" > "$out/$test.csv";;
    esac
done
"${CXX:-c++}" -std=c++20 -O1 -pipe -Wall -Wextra -Werror -pedantic -I"$src" Tests/SpotBrake.cpp -o "$out/SpotBrake"
"$out/SpotBrake" "$data" "$out/car" --torp > "$out/brakes.csv"
python3 Tests/LegacyContact.py "$data" "$out" > "$out/contact.csv"
if [[ ${3:-} != --local ]]; then
    bash Tests/ChapterUnity.sh
    bash Tests/StarletWorld.sh "$out/world" --summit
    for test in spot spare meet; do
        "$out/world/StarletWorld" "--$test" > "$out/$test-check.csv"
    done
    bash Tests/Chapters.sh "$out/mode" --extract
    "${cc[@]}" -I"$out/mode" Tests/ChapterMode.cpp -o "$out/mode/ChapterMode"
    dir=$(mktemp -d "$out/mode/run.XXXXXXXX")
    "$out/mode/ChapterMode" "$dir" --summit
    cp "$dir"/{cross,cross-trip}.csv "$out/"
fi
