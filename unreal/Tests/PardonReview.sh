#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 пропускает прогон других глав, FRAMES=1 или CLIP=1 добавляет рендеры.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Pardon}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --pardon
    cp "$profile/pardon-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/pardon-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --pardon
bash Tests/DawnDirections.sh "$w" Pardon
for part in Lines Sound Control Craft Rig; do
    "${cc[@]}" "Tests/Pardon$part.cpp" -o "$w/Pardon$part"
done
"$w/PardonLines" "$w/lines90.json" > "$w/pardon-lines.csv"
"$w/PardonSound" > "$w/pardon-sound.csv"
"$w/PardonSound" --peaks > "$w/pardon-peaks.csv"
"$w/PardonControl" > "$w/pardon-control.csv"
"$w/PardonCraft"
"$w/PardonRig" "$data" "$utug" > "$w/pardon-rig.txt"
"$w/PardonRig" "$data" "$utug" --skip > "$w/pardon-skip.txt"
"${cc[@]}" Tests/PardonEndings.cpp -o "$w/PardonEndings"
"$w/PardonEndings" > "$w/pardon-endings.csv"
python3 -B Tests/PardonRoad.py "$data" "$w"
for file in pardon-lines.csv lines90.json; do cmp "$w/$file" "Docs/Handoff/Pardon/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/PardonExport.cpp -o "$d/PardonExport"
    "$d/PardonExport" "$data" "$utug" "$d" 31 -1 > "$d/plan31.csv"
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3 --width 490)
    "${render[@]}" --pardon 31 --times 1.10 3.73 7.36 10.33 13.47 16.23 22.71 25.39 28.87 32.35 34.05 36.78 40.31 42.72 44.52 45.52 46.89 49.32 52.35 55.51 58.41 61.54 63.72 65.35 67.53 70.49 72.61
    times=(34.05 36.78 40.31 61.54)
    for t in "${times[@]}"; do cp "$d/t$t.jpg" "$d/p31t$t.jpg"; done
    for plan in 32 29; do
        "$d/PardonExport" "$data" "$utug" "$d" "$plan" -2 > "$d/plan$plan.csv"
        "${render[@]}" --pardon "$plan" --times "${times[@]}"
        for t in "${times[@]}"; do mv "$d/t$t.jpg" "$d/p${plan}t$t.jpg"; done
    done
    python3 -B Tests/PardonFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/PardonClip.cpp -o "$d/PardonClip"
        "$d/PardonClip" > "$d/pardon.s16"
        "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 2 --pardon 31 --width 480 \
            --times $(python3 -c 'print(*(36+i/8 for i in range(312)))')
        bash Tests/PardonClip.sh "$d" "$w/Pardon.mp4"
    fi
fi
