#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №79. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/HaltCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --halt
    cp "$profile/halt-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/halt-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --halt
bash Tests/DawnDirections.sh "$w" Halt >/dev/null
for part in Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines79.json"); fi
    "${cc[@]}" "Tests/Halt$part.cpp" -o "$w/Halt$part"
    "$w/Halt$part" "${args[@]}" > "$w/halt-${part,,}.csv"
done
for file in halt-lines.csv lines79.json; do cmp "$w/$file" "Docs/Handoff/Halt/$file"; done
"${cc[@]}" Tests/HaltSet.cpp -o "$w/HaltSet"
"$w/HaltSet" "$data" "$utug" > "$w/halt-rig.csv" 2> "$w/halt-set.csv" || { cat "$w/halt-set.csv" >&2; exit 1; }
"${cc[@]}" Tests/HaltReturn.cpp -o "$w/HaltReturn"
"$w/HaltReturn" "$data" "$utug" > "$w/halt-return.csv"
"${cc[@]}" Tests/HaltTicket.cpp -o "$w/HaltTicket"
"$w/HaltTicket" > "$w/halt-ticket.csv"
for part in Call Steps Clearance Door PaperHands Cradle; do
    "${cc[@]}" "Tests/Halt$part.cpp" -o "$w/Halt$part"
    args=("$data" "$utug")
    if [[ $part == Door ]]; then args=(); fi
    "$w/Halt$part" "${args[@]}" > "$w/halt-${part,,}.csv"
done
bash Tests/ChapterUnity.sh
python3 -B Tests/HaltRoad.py "$data" "$w"
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/HaltExport.cpp -o "$d/HaltExport"
    for plan in 1 2 3 4 5 6; do "$d/HaltExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv";done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 600 --threads 4 --samples 4)
    "${render[@]}" --halt 5 --times 1.60 4.61 7.58 10.03 11.88 14.33 18.04 19.95 22.70 24.75 26.59 29.14 33.26 35.88 39.69
    "${render[@]}" --halt 2 --times 13.13 18.32 20.69 33.12
    "${render[@]}" --halt 3 --times 19.55 21.44 27.93 30.81
    python3 -B Tests/HaltFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{HaltExport,parts79.txt,halt5_*.p35,plan5.csv} "$film/"
        "${cc[@]}" Tests/HaltClip.cpp -o "$w/HaltClip"
        "$w/HaltClip" > "$film/halt.s16"
        "$w/HaltClip" --sound | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/TwoTaps.m4a"
        mapfile -t times < <(python3 -c 'print(*(21.6+i/15 for i in range(144)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --halt 5 --times "${times[@]}"
        bash Tests/HaltClip.sh "$film" "$w/Halt.mp4"
    fi
fi
