#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №78. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/SpoolCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --spool
    cp "$profile/spool-runs.csv" "$profile/reply-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/spool-runs.csv" "$w/chapters/reply-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --spool
bash Tests/DawnDirections.sh "$w" Spool >/dev/null
for part in Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines78.json"); fi
    "${cc[@]}" "Tests/Spool$part.cpp" -o "$w/Spool$part"
    "$w/Spool$part" "${args[@]}" > "$w/spool-${part,,}.csv"
done
for file in spool-lines.csv lines78.json; do cmp "$w/$file" "Docs/Handoff/Spool/$file"; done
"${cc[@]}" Tests/SpoolSet.cpp -o "$w/SpoolSet"
"$w/SpoolSet" "$data" "$utug" > "$w/spool-rig.csv" 2> "$w/spool-set.csv" || { cat "$w/spool-set.csv" >&2; exit 1; }
"${cc[@]}" Tests/SpoolTouch.cpp -o "$w/SpoolTouch"
"$w/SpoolTouch" "$data" "$utug" > "$w/spool-touch.csv"
bash Tests/ChapterUnity.sh
python3 -B Tests/SpoolRoad.py "$data" "$w"
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/SpoolExport.cpp -o "$d/SpoolExport"
    for plan in 1 2 3 4 5 6; do "$d/SpoolExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv";done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 600 --threads 4 --samples 4)
    "${render[@]}" --spool 1 --times 1.60 3.90 6.55 9.22 13.86 17.53 20.75 23.19 25.95 28.66 31.63 35.14
    "${render[@]}" --spool 2 --times 11.40 14.07 26.32 32.01
    "${render[@]}" --spool 5 --times 10.82 13.97 21.02 23.58 26.49 29.15
    python3 -B Tests/SpoolFrames.py "$d" "$w" ${FIRST:+"$FIRST"}
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{SpoolExport,parts78.txt,spool1_*.p35,plan1.csv} "$film/"
        "${cc[@]}" Tests/SpoolClip.cpp -o "$w/SpoolClip"
        "$w/SpoolClip" > "$film/spool.s16"
        "$w/SpoolClip" --sound | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/Crossing.m4a"
        "$w/SpoolClip" --reply | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/Reply.m4a"
        mapfile -t times < <(python3 -c 'print(*(15.6+i/15 for i in range(186)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --spool 1 --times "${times[@]}"
        bash Tests/SpoolClip.sh "$film" "$w/Spool.mp4"
    fi
fi
