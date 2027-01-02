#!/usr/bin/env bash
# Из unreal/. Для полного клипа нужен локальный r02, bpy 4.3, Pillow, ffmpeg.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Home}
utug=${3:-$data}
w="$out/home"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/CheckoutReview.sh "$data" "$out" "$utug"
cp "$out/starlet/home-world.csv" "$out/river/base/chapters/home-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Home
for name in Desk Sound Cast Paths Relay; do
    extra=()
    if [[ $name == Sound || $name == Relay ]]; then extra=(Source/Posadka35/PosadkaMaster.cpp); fi
    "${cc[@]}" "Tests/Home$name.cpp" "${extra[@]}" -o "$w/Home$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "$w/Home$name" "${args[@]}" > "$w/home-${name,,}.csv"
done
python3 -B Tests/HomeRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/HomeRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/HomeExport.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/HomeExport"
    "$w/HomeExport" "$data" "$utug" "$w" 1 -1 > "$w/home-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 5 --samples 3)
    "${view[@]}" --home 1 --sequence
    "${view[@]}" --home 1 --times 1.7 3.8 5.5 8.2 10.4
    "${view[@]}" --home 2 --times 10.2
    "${view[@]}" --home 3 --times 12.5
    python3 -B Tests/HomeClip.py "$w"
fi
