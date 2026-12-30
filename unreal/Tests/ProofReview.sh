#!/usr/bin/env bash
# Из unreal/. При CLIPS=1 нужны Python с bpy, Pillow и ffmpeg. Проверка вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Proof}
utug=${3:-$data}
cast=${4:-$data}
w="$out/proof"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/AppraisalReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/proof-world.csv" "$out/river/base/chapters/proof-runs.csv" "$w/"
python3 -B Tests/ProofRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
bash Tests/DawnDirections.sh "$w" Proof
for name in Set Sound Cast Paths; do
    "${cc[@]}" "Tests/Proof$name.cpp" -o "$w/Proof$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "$w/Proof$name" "${args[@]}" > "$w/proof-${name,,}.csv"
done
python3 -B Tests/ProofRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/ProofExport.cpp -o "$w/ProofExport"
    "$w/ProofExport" "$data" "$utug" "$w" 3 -1 > "$w/proof-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --proof 1 --times 2.50 20.50
    "${view[@]}" --proof 2 --times 23.50 27.30
    "${view[@]}" --proof 4 --times 16 25
    "${view[@]}" --proof 3 --sequence
    python3 -B Tests/ProofClip.py "$w"
fi
