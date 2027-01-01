#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 пропускает прогон других глав, FRAMES=1 или CLIP=1 добавляет рендеры.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Rotor}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --rotor
    cp "$profile/rotor-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/rotor-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --rotor
bash Tests/DawnDirections.sh "$w" Rotor
python3 -B Tests/RotorSurvey.py "$data" "$w"
for part in Lines Sound Control Craft Rig; do
    "${cc[@]}" "Tests/Rotor$part.cpp" -o "$w/Rotor$part"
done
"$w/RotorLines" "$w/lines88.json" > "$w/rotor-lines.csv"
"$w/RotorSound" > "$w/rotor-sound.csv"
"$w/RotorSound" --peaks > "$w/rotor-peaks.csv"
"$w/RotorControl" > "$w/rotor-control.csv"
"$w/RotorCraft"
"$w/RotorRig" "$data" "$utug" > "$w/rotor-rig.csv"
"${cc[@]}" Tests/RoofEndings.cpp -o "$w/RoofEndings"
"$w/RoofEndings" > "$w/roof-endings.csv"
cmp "$w/roof-endings.csv" Docs/Handoff/Roof/roof-endings.csv
for file in rotor-lines.csv lines88.json; do cmp "$w/$file" "Docs/Handoff/Rotor/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/RotorExport.cpp -o "$d/RotorExport"
    "$d/RotorExport" "$data" "$utug" "$d" 1 -1 > "$d/plan1.csv"
    "$d/RotorExport" "$data" "$utug" "$d" 3 -2 > "$d/plan3.csv"
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 3 --samples 4 --width 490)
    "${render[@]}" --rotor 1 --times 1.02 7.31 10.26 13.08 16.63 19.53 22.45 25.25 28.73 30.15 31.54 35.20 46.10 49.69 52.29 55.56
    "${render[@]}" --rotor 3 --times 46.15 49.70 52.30 55.57
    python3 -B Tests/RotorFrames.py "$d" "$w"
    bash Tests/RotorHands.sh "$data" "$w" "$utug"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/RotorClip.cpp -o "$d/RotorClip"
        "$d/RotorClip" > "$d/rotor.s16"
        "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 2 --rotor 1 --width 480 \
            --times $(python3 -c 'print(*(15+i/10 for i in range(220)))')
        bash Tests/RotorClip.sh "$d" "$w/Rotor.mp4"
    fi
fi
