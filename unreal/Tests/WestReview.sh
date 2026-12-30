#!/usr/bin/env bash
# Из unreal/. Внешний контроль НЕ собирает модуль UE. CLIPS=1 включает AAC и P35M.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/West}
utug=${3:-$data}
w="$out/west"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
CLIPS=0 bash Tests/WardReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/west-runs.csv" "$w/"
for part in Stream Camera Sound World; do
    bash "Tests/West$part.sh" "$w"
done
for name in WestChoices WestDrive WestStage WestWorks MedicVan; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
"$w/WestChoices" > "$w/west-choices.csv"
"$w/WestDrive" > "$w/west-drive.csv"
"$w/WestStage" "$data" "$utug" > "$w/west-stage.csv"
"$w/WestWorks" > "$w/west-works.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    "$w/MedicVan" "$w" > "$w/west-van.csv"
    "$w/WestStage" "$data" "$utug" "$w" -1
else
    "$w/MedicVan" > "$w/west-van.csv"
fi
python3 -B Tests/WestRoute.py "$data" "$w" --ground "$out/TrafficGround"
