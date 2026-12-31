#!/usr/bin/env bash
# Из unreal/. Автономные проверки и экспорт реальных сцен, вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Duet}
utug=${3:-$data}
cast=${4:-$data}
song=Content/PosadkaStory/Music/r02.mp3
w="$out/duet"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/ProofReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/duet-world.csv" "$out/river/base/chapters/duet-runs.csv" "$w/"
python3 -B Tests/DuetRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
bash Tests/DawnDirections.sh "$w" Duet
for name in Set Sound Cast Paths; do
    args=()
    other=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $name == Sound ]]; then other=(Source/Posadka35/PosadkaMaster.cpp); args=("$song"); fi
    "${cc[@]}" "Tests/Duet$name.cpp" "${other[@]}" -o "$w/Duet$name"
    "$w/Duet$name" "${args[@]}" > "$w/duet-${name,,}.csv"
    if [[ $name == Sound ]]; then "$w/DuetSound" > "$w/duet-silent.csv"; fi
done
python3 -B Tests/DuetRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/DuetExport.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/DuetExport"
    "$w/DuetExport" "$data" "$utug" "$w" 2 0 -1 "$song" > "$w/duet-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --duet 1 --partner --times 5 8 11
    "${view[@]}" --duet 3 --partner --times 12
    "${view[@]}" --duet 4 --partner --times 15
    "${view[@]}" --duet 5 --partner --times 14.5
    "${view[@]}" --duet 2 --sequence
    python3 -B Tests/DuetClip.py "$w"
fi
