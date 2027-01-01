#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №84, FRAMES=1 для кадров Blender, CLIP=1 добавляет ролик.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/PriceCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --price
    cp "$profile/price-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/price-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --price
bash Tests/DawnDirections.sh "$w" Price >/dev/null
for part in Lines Sound Endings Set Rig; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines84.json"); fi
    if [[ $part == Rig ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Price$part.cpp" -o "$w/Price$part"
    "$w/Price$part" "${args[@]}" > "$w/price-${part,,}.csv"
done
"$w/PriceSound" --peaks > "$w/price-peaks.csv"
for file in price-lines.csv lines84.json; do cmp "$w/$file" "Docs/Handoff/Price/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/PriceExport.cpp -o "$d/PriceExport"
    for plan in {1..12}; do
        export_mesh=-2
        if [[ $plan == 5 ]]; then export_mesh=-1; fi
        "$d/PriceExport" "$data" "$utug" "$d" "$plan" "$export_mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --price 5 --width 490 --times 1.56 4.42 7.58 10.38 13.31 16.72 19.11 22.59 25.04 28.45 31.60 34.42 35.52 36.56 36.81 37.40 39.66 42.60 43.24 43.85 46.18 49.95 51.88 54.57 58.44
    "${render[@]}" --price 12 --width 490 --times 22.60 31.61 36.82 51.89 54.58 58.45
    python3 -B Tests/PriceFrames.py "$d" "$w"
    bash Tests/PriceReaction.sh "$data" "$w" "$utug" "$d"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/PriceClip.cpp -o "$d/PriceClip"
        "$d/PriceClip" > "$d/price.s16"
        "${render[@]}" --price 5 --width 480 --times $(python3 -c 'print(*(33+i/10 for i in range(204)))')
        bash Tests/PriceClip.sh "$d" "$w/Price.mp4"
    fi
fi
