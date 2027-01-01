#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №82, FRAMES=1 для кадров Blender, CLIP=1 добавляет ролик.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/GiftCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --line
    "$w/ChapterMode" "$profile" --gift
    cp "$profile/gift-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/gift-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/ChapterHud.sh "$w/hud" > "$w/chapter-hud.log"
bash Tests/StarletWorld.sh "$w" --gift
bash Tests/DawnDirections.sh "$w" Gift >/dev/null
for part in Lines Sound Endings Set Rig; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines82.json"); fi
    if [[ $part == Rig ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Gift$part.cpp" -o "$w/Gift$part"
    "$w/Gift$part" "${args[@]}" > "$w/gift-${part,,}.csv"
done
"$w/GiftSound" --peaks > "$w/gift-peaks.csv"
for file in gift-lines.csv lines82.json; do cmp "$w/$file" "Docs/Handoff/Gift/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/GiftExport.cpp -o "$d/GiftExport"
    for plan in {1..10}; do
        export_mesh=-2
        if [[ $plan == 9 ]]; then export_mesh=-1; fi
        "$d/GiftExport" "$data" "$utug" "$d" "$plan" "$export_mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --gift 9 --width 490 --times 1.5 4.6 7.1 10.7 13 16.5 19.5 22.9 25.4 27.95 30.94 33.32 37.25 40.01 43.2
    "${render[@]}" --gift 10 --width 490 --times 30.95
    python3 -B Tests/GiftFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/GiftClip.cpp -o "$d/GiftClip"
        "$d/GiftClip" > "$d/gift.s16"
        "${render[@]}" --gift 9 --width 480 --times $(python3 -c 'print(*(21+i/15 for i in range(171)))')
        bash Tests/GiftClip.sh "$d" "$w/Gift.mp4"
    fi
fi
