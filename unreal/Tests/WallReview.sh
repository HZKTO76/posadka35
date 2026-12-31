#!/usr/bin/env bash
# Из unreal/. Автономные проверки и экспорт сцены, вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Wall}
utug=${3:-$data}
cast=${4:-$data}
w="$out/wall"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/LetterReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/wall-world.csv" "$out/river/base/chapters/wall-runs.csv" "$w/"
# Подъезд и выходы те же, что в №42, с той же точки и радиусом.
bash Tests/DawnDirections.sh "$w" Wall
for name in Set Sound Cast Paths; do
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Wall$name.cpp" -o "$w/Wall$name"
    "$w/Wall$name" "${args[@]}" > "$w/wall-${name,,}.csv"
done
python3 -B Tests/WallRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/WallExport.cpp -o "$w/WallExport"
    "$w/WallExport" "$data" "$utug" "$w" 2 -1 > "$w/wall-cuts.csv"
    python3 -B Tests/WallCompare.py "$w"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --wall 2 --sequence
    python3 -B Tests/WallClip.py "$w"
fi
