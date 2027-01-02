#!/usr/bin/env bash
# Из unreal/. Клип и крупные планы только при CLIPS=1, используется запись r02.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Warm}
utug=${3:-$data}
cast=${4:-$data}
w="$out/warm"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/SpotReview.sh "$data" "$out" "$utug"
cp "$out/starlet/warm-world.csv" "$out/river/base/chapters/warm-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Warm
bash Tests/WarmFiles.sh "$w"
for name in Set Sound Cast Kasper Paths Watch Rim Seat Acting Focus Lines ReelSound; do
    extra=()
    if [[ $name == Sound || $name == Lines || $name == ReelSound ]]; then extra=(Source/Posadka35/PosadkaMaster.cpp); fi
    "${cc[@]}" "Tests/Warm$name.cpp" "${extra[@]}" -o "$w/Warm$name"
    args=()
    if [[ $name == Cast || $name == Watch || $name == Rim || $name == Seat || $name == Acting ]]; then args=("$data" "$utug"); fi
    if [[ $name == Focus ]]; then args=("$data" "$utug" "$cast"); fi
    if [[ $name == Kasper ]]; then args=("$cast/runtime/kasper_melange.rig"); fi
    "$w/Warm$name" "${args[@]}" > "$w/warm-${name,,}.csv"
done
# При наличии выпечки проверяем все три комплекта. У смокинга свой ворот в P35H.
wear=${P35_WARM_WARDROBE:-$data}
if [[ -n ${P35_WARM_WARDROBE:-} || -d "$wear/runtime/wardrobe" ]]; then
    "${cc[@]}" Tests/WarmCollar.cpp -o "$w/WarmCollar"
    for slot in 1 2 3; do
        "$w/WarmCollar" "$data" "$utug" "$wear" "$slot" > "$w/warm-collar-$slot.csv"
    done
fi
python3 -B Tests/WarmRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/WarmRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/WarmExport.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/WarmExport"
    "$w/WarmExport" "$data" "$utug" "$cast" "$w" 3 -1 > "$w/warm-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --cast "$cast" --width 576 --threads 4 --samples 3)
    "${view[@]}" --warm 1 --times 10.1
    "${view[@]}" --warm 2 --times 9.9
    "${view[@]}" --warm 3 --sequence
    python3 -B Tests/WarmClip.py "$w"
fi
