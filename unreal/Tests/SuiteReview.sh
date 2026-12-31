#!/usr/bin/env bash
# Из unreal/. ROAD=1 проверяет P35M. CLIPS=1 требует bpy, Pillow и FFmpeg.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/SuiteCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/suite-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
bash Tests/StarletWorld.sh "$w" --suite
for part in Suite Fund BankYard; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
for part in Set Lines Profiles Sound Paths Cast; do
    args=()
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines60.json"); fi
    "${cc[@]}" "Tests/Suite$part.cpp" -o "$w/Suite$part"
    "$w/Suite$part" "${args[@]}" > "$w/suite-${part,,}.csv"
done
for file in suite-lines.csv suite-profiles.csv lines60.json; do cmp "$w/$file" "Docs/Handoff/Suite/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 "${opts[@]}" Tests/TrafficGround.cpp -o "$w/TrafficGround"
    python3 -B Tests/SuiteRoad.py "$data" "$w" --ground "$w/TrafficGround"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/SuiteExport.cpp -o "$q/SuiteExport"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --suite)
    for plan in 2 1; do
        "$q/SuiteExport" "$data" "$utug" "$q" "$plan" -1 > "$q/plan$plan.csv"
        if [[ $plan == 2 ]]; then
            "${view[@]}" 2 --times 28.50 30.25 46.00
            for f in 28.50 30.25 46.00; do cp "$q/t$f.jpg" "$q/p2-$f.jpg"; done
        else
            "${view[@]}" 1 --sequence
        fi
    done
    python3 -B Tests/SuiteClip.py "$q" "$w"
fi
