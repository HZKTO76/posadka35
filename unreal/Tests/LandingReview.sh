#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 пропускает прогон других глав, FRAMES=1 или CLIP=1 добавляет рендеры.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Landing}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --landing
    cp "$profile/landing-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/landing-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --landing
bash Tests/DawnDirections.sh "$w" Landing
for part in Lines Sound Control Craft Rig; do
    "${cc[@]}" "Tests/Landing$part.cpp" -o "$w/Landing$part"
done
"$w/LandingLines" "$w/lines89.json" > "$w/landing-lines.csv"
"$w/LandingSound" > "$w/landing-sound.csv"
"$w/LandingSound" --peaks > "$w/landing-peaks.csv"
"$w/LandingControl" > "$w/landing-control.csv"
"$w/LandingCraft"
"$w/LandingRig" "$data" "$utug" > "$w/landing-rig.txt"
"${cc[@]}" Tests/RoofEndings.cpp -o "$w/RoofEndings"
"$w/RoofEndings" > "$w/roof-endings.csv"
cmp "$w/roof-endings.csv" Docs/Handoff/Roof/roof-endings.csv
for file in landing-lines.csv lines89.json; do cmp "$w/$file" "Docs/Handoff/Landing/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/LandingExport.cpp -o "$d/LandingExport"
    "$d/LandingExport" "$data" "$utug" "$d" 35 -1 > "$d/plan35.csv"
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3 --width 490)
    "${render[@]}" --landing 35 --times 9.92 16.15 21.41 28.75 31.56 34.62 38.11 40.73 42.86 43.78 44.24 44.99 46.75 49.31 52.97 54.34 56.45 60.50
    times=(44.29 45.05 49.52 53.47 56.51 60.55)
    for plan in 33 34 35; do
        if [[ $plan != 35 ]]; then
            "$d/LandingExport" "$data" "$utug" "$d" "$plan" -2 > "$d/plan$plan.csv"
        fi
        "${render[@]}" --landing "$plan" --times "${times[@]}"
        for t in "${times[@]}"; do mv "$d/t$t.jpg" "$d/p${plan}t$t.jpg"; done
    done
    python3 -B Tests/LandingFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/LandingClip.cpp -o "$d/LandingClip"
        "$d/LandingClip" > "$d/landing.s16"
        "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 2 --landing 35 --width 480 \
            --times $(python3 -c 'print(*(27+i/10 for i in range(315)))')
        bash Tests/LandingClip.sh "$d" "$w/Landing.mp4"
    fi
fi
