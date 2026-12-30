#!/usr/bin/env bash
# Проверка из unreal/ на данных статического мира и актёров проекта.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Delivery}
utug=${3:-$data}
w="$out/delivery"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/HomeReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/delivery-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Delivery
for name in Cargo Sound Paths; do
    "${cc[@]}" "Tests/Delivery$name.cpp" -o "$w/Delivery$name"
    "$w/Delivery$name" > "$w/delivery-${name,,}.csv"
done
python3 -B Tests/DeliveryRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround" --cargo "$w/DeliveryCargo"
python3 -B Tests/DeliveryRates.py "$w"
