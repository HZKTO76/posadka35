#!/usr/bin/env bash
# Из unreal/. Включает путь через №28 и все предыдущие сценарии глав.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Steps}
utug=${3:-$data}
w="$out/steps"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/DawnReview.sh "$data" "$out" "$utug"
cp "$out/starlet/steps-world.csv" "$out/river/base/chapters/steps-runs.csv" "$w/"
CLIPS=0 bash Tests/StepsSound.sh "$w"
for name in StepsPaths StepsCast StepsPose StepsBalcony StepsHud; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "$out/starlet/Bronze" "$w" > "$w/bronze.csv"
fi
"$w/StepsBalcony" "${args[@]}" > "$w/steps-balcony.csv"
"$w/StepsPaths" > "$w/steps-paths.csv"
"$w/StepsPose" "$data" "$utug" > "$w/steps-pose.csv"
"$w/StepsCast" "$data" "$utug" > "$w/steps-cast.csv"
"$w/StepsHud"
python3 -B Tests/StepsRates.py "$w"
