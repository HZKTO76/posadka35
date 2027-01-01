#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №80. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/ReelCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --reel
    cp "$profile/reel-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/reel-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --reel
bash Tests/DawnDirections.sh "$w" Reel >/dev/null
for part in Lines Sound Endings; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines80.json"); fi
    "${cc[@]}" "Tests/Reel$part.cpp" -o "$w/Reel$part"
    "$w/Reel$part" "${args[@]}" > "$w/reel-${part,,}.csv"
done
for file in reel-lines.csv lines80.json; do cmp "$w/$file" "Docs/Handoff/Reel/$file"; done
"${cc[@]}" Tests/ReelSet.cpp -o "$w/ReelSet"
"$w/ReelSet" "$data" "$utug" > "$w/reel-rig.csv" 2> "$w/reel-set.csv" || { cat "$w/reel-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
python3 -B Tests/ReelRoad.py "$data" "$w"
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/ReelExport.cpp -o "$d/ReelExport"
    for plan in {1..12}; do "$d/ReelExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv";done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 600 --threads 4 --samples 4)
    "${render[@]}" --reel 9 --times 20.64 24.54 25.39 27.11 30.72 18.13 1.74 4.53 7.66 10.54 13.31 15.78 36.53 39.98
    "${render[@]}" --reel 1 --times 17.95 21.55 33.63
    "${render[@]}" --reel 8 --times 7.84 11.15 18.37 21.43 31.12 34.11
    python3 -B Tests/ReelFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{ReelExport,parts80.txt,reel9_*.p35,plan9.csv} "$film/"
        "${cc[@]}" Tests/ReelClip.cpp -o "$w/ReelClip"
        "$w/ReelClip" > "$film/reel.s16"
        "$w/ReelClip" --sound | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/Flash.m4a"
        mapfile -t times < <(python3 -c 'print(*(20+i/15 for i in range(189)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --reel 9 --times "${times[@]}"
        bash Tests/ReelClip.sh "$film" "$w/Reel.mp4"
    fi
fi
