#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №75. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/PierCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --pier
    cp "$profile/pier-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/pier-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --pier
bash Tests/DawnDirections.sh "$w" Pier >/dev/null
for part in Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines75.json"); fi
    "${cc[@]}" "Tests/Pier$part.cpp" -o "$w/Pier$part"
    "$w/Pier$part" "${args[@]}" > "$w/pier-${part,,}.csv"
done
for file in pier-lines.csv lines75.json; do cmp "$w/$file" "Docs/Handoff/Pier/$file"; done
"${cc[@]}" Tests/PierSet.cpp -o "$w/PierSet"
"$w/PierSet" "$data" "$utug" > "$w/pier-rig.csv" 2> "$w/pier-set.csv" || { cat "$w/pier-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/PierExport.cpp -o "$d/PierExport"
    for plan in 1 2 3 4; do
        "$d/PierExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 6)
    "${render[@]}" --pier 1 --times 1.40 4.40 6.70 8.40 9.62 10.08 10.28 11.70 14.20 17.17 19.86 21.81 22.90 23.99 25.60 27.30 30.00 33.10
    "${render[@]}" --pier 2 --times 9.04 20.96 22.94
    "${render[@]}" --pier 4 --times 10.17 19.08
    if [[ -n ${LOCKED:-} ]]; then : "${FIRST:?also set FIRST for the first camera pass}"; fi
    python3 -B Tests/PierFrames.py "$d" "$w" ${FIRST:+"$FIRST"} ${LOCKED:+"$LOCKED"}
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{PierExport,parts75.txt,pier1_*.p35,plan1.csv} "$film/"
        "${cc[@]}" Tests/PierClip.cpp -o "$w/PierClip"
        "$w/PierClip" > "$film/pier.s16"
        mapfile -t times < <(python3 -c 'print(*(start+i/15 for start in (9.1,20.1) for i in range(54)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --pier 1 --times "${times[@]}"
        bash Tests/PierClip.sh "$film" "$w/Pier.mp4"
    fi
fi
