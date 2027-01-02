#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 пропускает прогон других глав, FRAMES=1 или CLIP=1 добавляет рендеры.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Desk}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --desk
    cp "$profile/desk-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/desk-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --desk
bash Tests/DawnDirections.sh "$w" Desk
for part in Lines Sound Control Craft Rig Strike Sheet; do
    "${cc[@]}" "Tests/Desk$part.cpp" -o "$w/Desk$part"
done
"$w/DeskLines" "$w/lines91.json" > "$w/desk-lines.csv"
"$w/DeskSound" > "$w/desk-sound.csv"
"$w/DeskSound" --peaks > "$w/desk-peaks.csv"
"$w/DeskControl" > "$w/desk-control.csv"
"$w/DeskCraft"
"$w/DeskRig" "$data" "$utug" > "$w/desk-rig.txt"
"$w/DeskStrike" "$data" "$utug" > "$w/desk-strike.csv"
"$w/DeskStrike" "$data" "$utug" --switch > "$w/desk-switch.csv"
"$w/DeskSheet" > "$w/desk-sheet.csv"
"${cc[@]}" Tests/OfferEndings.cpp -o "$w/OfferEndings"
"$w/OfferEndings" > "$w/desk-endings.csv"
for file in desk-lines.csv lines91.json; do cmp "$w/$file" "Docs/Handoff/Desk/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/DeskExport.cpp -o "$d/DeskExport"
    "$d/DeskExport" "$data" "$utug" "$d" 24 -1 > "$d/plan24.csv"
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 4 --width 490)
    "${render[@]}" --desk 24 --times 0.52 2.55 3.83 7.31 10.55 13.24 16.35 19.54 22.35 25.11 28.35 31.40 34.73 37.07 38.59 40.46 42.80 44.58 45.11 46.30 49.55 52.24 55.84
    times=(31.40 34.73 37.07 38.59 44.58 52.24)
    for t in "${times[@]}"; do cp "$d/t$t.jpg" "$d/p24t$t.jpg"; done
    for plan in 23 22; do
        "$d/DeskExport" "$data" "$utug" "$d" "$plan" -2 > "$d/plan$plan.csv"
        "${render[@]}" --desk "$plan" --times "${times[@]}"
        for t in "${times[@]}"; do mv "$d/t$t.jpg" "$d/p${plan}t$t.jpg"; done
    done
    python3 -B Tests/DeskFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/DeskClip.cpp -o "$d/DeskClip"
        "$d/DeskClip" > "$d/desk.s16"
        "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 2 --desk 24 --width 480 \
            --times $(python3 -c 'print(*(18+i/8 for i in range(312)))')
        bash Tests/DeskClip.sh "$d" "$w/Desk.mp4"
    fi
fi
