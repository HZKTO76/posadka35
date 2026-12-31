#!/usr/bin/env bash
# Из unreal/. ROAD=1 проверяет P35M, CLIPS=1 требует bpy, Pillow и FFmpeg.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/FundCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/fund-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
bash Tests/StarletWorld.sh "$w" --fund
for part in Fund Escape Advance; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
for part in Set Lines Profiles Sound Cast; do
    args=()
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Fund$part.cpp" -o "$w/Fund$part"
    "$w/Fund$part" "${args[@]}" > "$w/fund-${part,,}.csv"
done
cmp "$w/fund-lines.csv" Docs/Handoff/Fund/fund-lines.csv
cmp "$w/fund-profiles.csv" Docs/Handoff/Fund/fund-profiles.csv
if [[ ${ROAD:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 "${opts[@]}" Tests/TrafficGround.cpp -o "$w/TrafficGround"
    python3 -B Tests/FundRoad.py "$data" "$w" --ground "$w/TrafficGround"
    cmp "$w/PosadkaFundRoad.h" "$src/PosadkaFundRoad.h"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/FundExport.cpp -o "$q/FundExport"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 5 --fund)
    for plan in 1 2 3; do
        "$q/FundExport" "$data" "$utug" "$q" "$plan" -1 > "$q/plan$plan.csv"
        if [[ $plan != 3 ]]; then
            "${view[@]}" "$plan" --times 28.00
            cp "$q/t28.00.jpg" "$q/p$plan-28.00.jpg"
        fi
    done
    "${view[@]}" 3 --sequence
    python3 -B Tests/FundClip.py "$q" "$w"
fi
