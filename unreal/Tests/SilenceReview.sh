#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №76. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/SilenceCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --silence
    cp "$profile/silence-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/silence-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --silence
bash Tests/DawnDirections.sh "$w" Silence >/dev/null
for part in Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines76.json"); fi
    "${cc[@]}" "Tests/Silence$part.cpp" -o "$w/Silence$part"
    "$w/Silence$part" "${args[@]}" > "$w/silence-${part,,}.csv"
done
for file in silence-lines.csv lines76.json; do cmp "$w/$file" "Docs/Handoff/Silence/$file"; done
"${cc[@]}" Tests/SilenceSet.cpp -o "$w/SilenceSet"
"$w/SilenceSet" "$data" "$utug" > "$w/silence-rig.csv" 2> "$w/silence-set.csv" || { cat "$w/silence-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/SilenceExport.cpp -o "$d/SilenceExport"
    for plan in 1 2 3 4; do
        "$d/SilenceExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 5)
    "${render[@]}" --silence 2 --times 1.15 3.41 4.70 6.80 9.57 11.42 12.82 13.66 16.66 19.61 22.12 24.60 25.86 26.15 26.68 29.80 32.95 35.10
    "${render[@]}" --silence 1 --times 31.87
    "${render[@]}" --silence 3 --times 23.41 27.52
    "${render[@]}" --silence 4 --times 1.74 30.55
    if [[ -n ${LOCKED:-} ]]; then : "${FIRST:?also set FIRST for the first camera pass}"; fi
    python3 -B Tests/SilenceFrames.py "$d" "$w" ${FIRST:+"$FIRST"} ${LOCKED:+"$LOCKED"}
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{SilenceExport,parts76.txt,silence2_*.p35,plan2.csv} "$film/"
        "${cc[@]}" Tests/SilenceClip.cpp -o "$w/SilenceClip"
        "$w/SilenceClip" > "$film/silence.s16"
        mapfile -t times < <(python3 -c 'print(*(start+i/15 for start,n in ((10.8,72),(23.,66)) for i in range(n)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --silence 2 --times "${times[@]}"
        bash Tests/SilenceClip.sh "$film" "$w/Silence.mp4"
    fi
fi
