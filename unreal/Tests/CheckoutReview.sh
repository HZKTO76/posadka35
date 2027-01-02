#!/usr/bin/env bash
# Из unreal/. CLIPS=1 дополнительно требует bpy 4.3 (BPY), Pillow и ffmpeg.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Checkout}
utug=${3:-$data}
w="$out/checkout"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/FamiliarReview.sh "$data" "$out" "$utug"
cp "$out/starlet/checkout-world.csv" "$out/river/base/chapters/checkout-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Checkout
for name in Set Masks Sound Cast Paths; do
    "${cc[@]}" "Tests/Checkout$name.cpp" -o "$w/Checkout$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "$w/Checkout$name" "${args[@]}" > "$w/checkout-${name,,}.csv"
done
"${cc[@]}" Tests/CheckoutMotion.cpp -o "$w/CheckoutMotion"
"$w/CheckoutMotion" "$data" "$w/checkout-motion.csv" "$utug" > "$w/checkout-motion.txt"
python3 -B Tests/CheckoutRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
python3 -B Tests/CheckoutRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/CheckoutExport.cpp -o "$w/CheckoutExport"
    "$w/CheckoutExport" "$data" "$utug" "$w" -1 > "$w/checkout-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --checkout --width 672 --threads 5 --samples 4)
    "${view[@]}" --sequence
    "${view[@]}" --times 2.80 3.19
    "${view[@]}" --bare --times 2.80 3.19
    python3 -B Tests/CheckoutClip.py "$w"
fi
