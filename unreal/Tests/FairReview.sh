#!/usr/bin/env bash
# Из unreal/. Весь путь до №31, затем проверки ярмарки на реальных тайлах.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Fair}
utug=${3:-$data}
w="$out/fair"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/DelightsReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/fair-runs.csv" "$w/"
bash Tests/FairSound.sh "$w"
bash Tests/FairDirections.sh "$w"
bash Tests/FairWorld.sh "$w" > "$w/fair-world.csv"
"${cc[@]}" Tests/FairStall.cpp -o "$w/FairStall"
"${cc[@]}" Tests/FairPaths.cpp -o "$w/FairPaths"
"$w/FairPaths" > "$w/fair-paths.csv"
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "${cc[@]}" Tests/FairClip.cpp -o "$w/FairClip"
    "$w/FairClip" "$w/fair.s16" > "$w/fair-clip.csv"
fi
"$w/FairStall" "${args[@]}" > "$w/fair-mesh.csv"
python3 -B Tests/FairRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/FairRates.py "$w"
