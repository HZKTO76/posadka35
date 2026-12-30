#!/usr/bin/env bash
# Из unreal/. При CLIPS=1 нужны Python с bpy, Pillow и ffmpeg. Проверка вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Market}
utug=${3:-$data}
cast=${4:-$data}
w="$out/market"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/WarmReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/market-world.csv" "$out/river/base/chapters/market-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Market
for name in Set Sound Cast Paths; do
    extra=()
    if [[ $name == Sound ]]; then extra=(Source/Posadka35/PosadkaMaster.cpp); fi
    "${cc[@]}" "Tests/Market$name.cpp" "${extra[@]}" -o "$w/Market$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "$w/Market$name" "${args[@]}" > "$w/market-${name,,}.csv"
done
python3 -B Tests/MarketRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/MarketRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/MarketExport.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/MarketExport"
    "$w/MarketExport" "$data" "$utug" 0 "$w" 3 -1 > "$w/market-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --market 1 --partner --times 2.5 5.1
    "${view[@]}" --market 2 --times 4.5 5.2 26.4
    "${view[@]}" --market 3 --sequence
    python3 -B Tests/MarketClip.py "$w"
fi
