#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №83, FRAMES=1 для кадров Blender, CLIP=1 добавляет ролик.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/WharfCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --wharf
    cp "$profile/wharf-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/wharf-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --wharf
python3 -B Tests/WharfRoad.py "$data" "$w"
bash Tests/DawnDirections.sh "$w" Wharf >/dev/null
for part in Lines Sound Endings Set Rig; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines83.json"); fi
    if [[ $part == Rig ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Wharf$part.cpp" -o "$w/Wharf$part"
    "$w/Wharf$part" "${args[@]}" > "$w/wharf-${part,,}.csv"
done
"$w/WharfSound" --peaks > "$w/wharf-peaks.csv"
for file in wharf-lines.csv lines83.json; do cmp "$w/$file" "Docs/Handoff/Wharf/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/WharfExport.cpp -o "$d/WharfExport"
    for plan in {1..12}; do
        export_mesh=-2
        if [[ $plan == 9 ]]; then export_mesh=-1; fi
        "$d/WharfExport" "$data" "$utug" "$d" "$plan" "$export_mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --wharf 9 --width 490 --times 1.65 4.33 7.19 10.50 13.20 16.75 19.02 22.41 25.73 26.71 27.37 28.29 30.63 33.67 36.70 40.15 43.24 45.94 49.05
    "${render[@]}" --wharf 11 --width 490 --times 26.70 28.30 30.64
    python3 -B Tests/WharfFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/WharfClip.cpp -o "$d/WharfClip"
        "$d/WharfClip" > "$d/wharf.s16"
        "${render[@]}" --wharf 9 --width 480 --times $(python3 -c 'print(*(24+i/10 for i in range(144)))')
        bash Tests/WharfClip.sh "$d" "$w/Wharf.mp4"
    fi
fi
