#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №85, FRAMES=1 для кадров Blender, CLIP=1 добавляет ролик.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/GraceCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --grace
    cp "$profile/grace-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/grace-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --grace
python3 -B Tests/GraceRoad.py "$data" "$w"
bash Tests/DawnDirections.sh "$w" Grace >/dev/null
for part in Lines Sound Endings Set Rig; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines85.json"); fi
    if [[ $part == Rig ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Grace$part.cpp" -o "$w/Grace$part"
    "$w/Grace$part" "${args[@]}" > "$w/grace-${part,,}.csv"
done
"$w/GraceSound" --peaks > "$w/grace-peaks.csv"
for file in grace-lines.csv lines85.json; do cmp "$w/$file" "Docs/Handoff/Grace/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/GraceExport.cpp -o "$d/GraceExport"
    for plan in {1..16}; do
        export_mesh=-2
        if [[ $plan == 7 ]]; then export_mesh=-1; fi
        "$d/GraceExport" "$data" "$utug" "$d" "$plan" "$export_mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --grace 7 --width 490 --times 1.56 4.33 7.47 10.11 13.56 16.77 19.43 22.40 25.31 28.53 31.51 34.39 35.43 36.72 37.03 38.38 39.65 40.72 43.32 46.55 49.54 52.02 54.84 58.44 41.22
    "${render[@]}" --grace 16 --width 490 --times 22.41 25.32 31.52 36.73 37.04 39.66 40.73 43.33
    python3 -B Tests/GraceFrames.py "$d" "$w"
    bash Tests/GraceReaction.sh "$data" "$w" "$utug" "$d"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/GraceClip.cpp -o "$d/GraceClip"
        "$d/GraceClip" > "$d/grace.s16"
        "${render[@]}" --grace 7 --width 480 --times $(python3 -c 'print(*(33+i/10 for i in range(234)))')
        bash Tests/GraceClip.sh "$d" "$w/Grace.mp4"
    fi
fi
