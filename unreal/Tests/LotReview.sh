#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №77. FRAMES=1 для Blender. CLIP=1 также собирает видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/LotCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --lot
    cp "$profile/lot-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/lot-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --lot
bash Tests/DawnDirections.sh "$w" Lot >/dev/null
for part in Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines77.json"); fi
    "${cc[@]}" "Tests/Lot$part.cpp" -o "$w/Lot$part"
    "$w/Lot$part" "${args[@]}" > "$w/lot-${part,,}.csv"
done
for file in lot-lines.csv lines77.json; do cmp "$w/$file" "Docs/Handoff/Lot/$file"; done
"${cc[@]}" Tests/LotSet.cpp -o "$w/LotSet"
"$w/LotSet" "$data" "$utug" > "$w/lot-rig.csv" 2> "$w/lot-set.csv" || { cat "$w/lot-set.csv" >&2; exit 1; }
"${cc[@]}" Tests/LotActing.cpp -o "$w/LotActing"
"$w/LotActing" "$data" "$utug" > "$w/lot-acting.csv"
bash Tests/ChapterUnity.sh
if [[ ${REACTION:-0} == 1 ]]; then
    film="$w/reaction"
    mkdir -p "$film"
    "${cc[@]}" Tests/LotExport.cpp -o "$film/LotExport"
    "$film/LotExport" "$data" "$utug" "$film" 3 -1 > "$film/cue3.csv"
    "${cc[@]}" Tests/LotClip.cpp -o "$w/LotClip"
    "$w/LotClip" --reaction > "$film/reaction.s16"
    read -ra times <<< "$(python3 -B Tests/ApronReaction.py --lot --times)"
    [[ ${#times[@]} == 168 ]]
    "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 3 --samples 12 --no-denoise --lot 3 --times "${times[@]}"
    python3 -B Tests/ApronReaction.py --lot "$film" "$w/playback"
fi
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/LotExport.cpp -o "$d/LotExport"
    for plan in 1 2 3 4; do
        "$d/LotExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 4)
    "${render[@]}" --lot 2 --times 1.40 3.86 6.50 9.54 9.76 12.40 15.30 18.00 19.85 22.23 24.59 27.72 30.76 33.68 36.00
    "${render[@]}" --lot 3 --times 21.94 25.20 27.32 30.53 33.84
    "${render[@]}" --lot 4 --times 9.88 12.58 24.48
    if [[ -n ${LOCKED:-} ]]; then : "${FIRST:?also set FIRST for the first camera pass}"; fi
    python3 -B Tests/LotFrames.py "$d" "$w" ${FIRST:+"$FIRST"} ${LOCKED:+"$LOCKED"}
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{LotExport,parts77.txt,lot3_*.p35,plan3.csv} "$film/"
        "${cc[@]}" Tests/LotClip.cpp -o "$w/LotClip"
        "$w/LotClip" > "$film/lot.s16"
        "$w/LotClip" --compare | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/Roma.m4a"
        mapfile -t times < <(python3 -c 'print(*(start+i/15 for start,n in ((8.4,42),(14.,66),(21.,78)) for i in range(n)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --lot 3 --times "${times[@]}"
        bash Tests/LotClip.sh "$film" "$w/Lot.mp4"
    fi
fi
