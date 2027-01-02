#!/usr/bin/env bash
# Из unreal/. Клип по запросу, с локальной записью r02. Только внешняя проверка.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Spot}
utug=${3:-$data}
w="$out/spot"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/DeliveryReview.sh "$data" "$out" "$utug"
cp "$out/starlet/spot-world.csv" "$out/river/base/chapters/spot-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Spot
for name in Set Sound Cast Brake; do
    extra=()
    if [[ $name == Sound ]]; then extra=(Source/Posadka35/PosadkaMaster.cpp); fi
    if [[ $name == Brake ]]; then extra+=(-O1 -pipe); fi
    "${cc[@]}" "Tests/Spot$name.cpp" "${extra[@]}" -o "$w/Spot$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $name == Brake ]]; then
        args=("$data")
        if [[ ${CLIPS:-0} == 1 ]]; then args+=("$w"); fi
    fi
    "$w/Spot$name" "${args[@]}" > "$w/spot-${name,,}.csv"
done
"${cc[@]}" Tests/SpotMotion.cpp -o "$w/SpotMotion"
"$w/SpotMotion" "$data" "$w/spot-motion.csv" "$utug" > "$w/spot-motion.txt"
python3 -B Tests/SpotRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/SpotRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/SpotExport.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/SpotExport"
    "$w/SpotExport" "$data" "$utug" "$w" 1 -1 > "$w/spot-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 5 --samples 3)
    "${view[@]}" --spot 1 --sequence
    "${view[@]}" --spot 2 --times 12.64
    "${view[@]}" --spot 3 --times 12.67
    python3 -B Tests/SpotClip.py "$w"
fi
