#!/usr/bin/env bash
# Из unreal/. Дополнительно к проверкам пролога и первой половины второй главы.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Delights}
utug=${3:-$data}
w="$out/delights"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/StepsReview.sh "$data" "$out" "$utug"
cp "$out/starlet/delights-world.csv" "$out/river/base/chapters/delights-runs.csv" "$w/"
CLIPS=0 bash Tests/DelightsSound.sh "$w"
for name in DelightsPaths DelightsCast DelightsPose DelightsRoom DelightsDesk DelightsHud; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
assets=''
if [[ ${CLIPS:-0} == 1 ]]; then assets="$w"; fi
"$w/DelightsRoom" > "$w/delights-room.csv"
"$w/DelightsDesk" > "$w/delights-desk.csv"
"$w/DelightsPaths" > "$w/delights-paths.csv"
"$w/DelightsPose" "$data" "$utug" > "$w/delights-pose.csv"
"$w/DelightsCast" "$data" "$utug" > "$w/delights-cast.csv"
"$w/DelightsCast" "$data" "$utug" "$assets" > "$w/delights-mesh.csv"
"$w/DelightsHud"
python3 -B Tests/DelightsRates.py "$w"
