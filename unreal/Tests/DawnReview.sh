#!/usr/bin/env bash
# Из unreal/. Включает путь через №27 и все предыдущие сценарии глав.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Dawn}
utug=${3:-$data}
w="$out/dawn"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/BillReview.sh "$data" "$out" "$utug"
cp "$out/starlet/dawn-world.csv" "$out/river/base/chapters/dawn-runs.csv" "$w/"
CLIPS=0 bash Tests/DawnSound.sh "$w"
bash Tests/DawnDirections.sh "$w"
for name in DawnPaths DawnParcel DawnCast DawnHud; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "$out/starlet/StarletRoom" "$w" > "$w/room.csv"
    "$out/starlet/Bronze" "$w" > "$w/bronze.csv"
fi
"$w/DawnCast" "$data" "$utug" > "$w/dawn-cast.csv"
"$w/DawnParcel" "${args[@]}" > "$w/dawn-parcel.csv"
"$w/DawnPaths" > "$w/dawn-paths.csv"
"$w/DawnHud"
python3 -B Tests/DawnRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/DawnRates.py "$w"
