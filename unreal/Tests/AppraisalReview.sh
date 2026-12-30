#!/usr/bin/env bash
# Из unreal/. При CLIPS=1 нужны Python с bpy, Pillow и ffmpeg. Проверка вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Appraisal}
utug=${3:-$data}
cast=${4:-$data}
w="$out/appraisal"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/MarketReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/appraisal-world.csv" "$out/river/base/chapters/appraisal-runs.csv" "$w/"
bash Tests/DawnDirections.sh "$w" Appraisal
for name in Set Sound Cast Paths; do
    "${cc[@]}" "Tests/Appraisal$name.cpp" -o "$w/Appraisal$name"
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "$w/Appraisal$name" "${args[@]}" > "$w/appraisal-${name,,}.csv"
done
python3 -B Tests/AppraisalRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/AppraisalExport.cpp -o "$w/AppraisalExport"
    "$w/AppraisalExport" "$data" "$utug" "$w" 3 -1 > "$w/appraisal-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --appraisal 1 --times 2 13.2
    "${view[@]}" --appraisal 4 --times 6.6
    "${view[@]}" --appraisal 2 --times 18.1 21.9 23.3
    "${view[@]}" --appraisal 3 --sequence
    python3 -B Tests/AppraisalClip.py "$w"
fi
