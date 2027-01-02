#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. FRAMES=1 для Blender, CLIP=1 для видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/ApronCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --apron
    cp "$profile/apron-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/apron-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --apron
sed -n '/^void UPosadkaHero::StarletTake(/,/^}/p' "$src/PosadkaHero.cpp" > "$w/ApronMonitor.inl"
"${cc[@]}" Tests/ApronMonitor.cpp -o "$w/ApronMonitor"
"$w/ApronMonitor"
bash Tests/DawnDirections.sh "$w" Apron >/dev/null
track=${TRACK:-Content/PosadkaStory/Music/r02.mp3}
for part in Paths Lines Sound; do
    args=()
    extra=()
    if [[ $part == Sound ]]; then
        extra=("$src/PosadkaMaster.cpp")
        if [[ -f $track ]]; then args=("$track"); fi
    fi
    if [[ $part == Lines ]]; then args=("$w/lines73.json"); fi
    "${cc[@]}" "Tests/Apron$part.cpp" "${extra[@]}" -o "$w/Apron$part"
    "$w/Apron$part" "${args[@]}" > "$w/apron-${part,,}.csv"
done
for file in apron-lines.csv lines73.json; do cmp "$w/$file" "Docs/Handoff/Apron/$file"; done
"${cc[@]}" Tests/ApronSet.cpp -o "$w/ApronSet"
"$w/ApronSet" "$data" "$utug" > "$w/apron-rig.csv" 2> "$w/apron-set.csv" || { cat "$w/apron-set.csv" >&2; exit 1; }
"${cc[@]}" Tests/ApronActing.cpp -o "$w/ApronActing"
"$w/ApronActing" "$data" "$utug" > "$w/apron-acting.csv"
bash Tests/ChapterUnity.sh
if [[ ${REACTION:-0} == 1 ]]; then
    film="$w/reaction"
    mkdir -p "$film"
    "${cc[@]}" Tests/ApronExport.cpp -o "$film/ApronExport"
    "$film/ApronExport" "$data" "$utug" "$film" 1 -1 > "$film/cue1.csv"
    "${cc[@]}" Tests/ApronClip.cpp "$src/PosadkaMaster.cpp" -o "$w/ApronClip"
    "$w/ApronClip" "$track" --reaction > "$film/reaction.s16"
    read -ra times <<< "$(python3 -B Tests/ApronReaction.py --times)"
    [[ ${#times[@]} == 144 ]]
    "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 18 --no-denoise --apron 1 --times "${times[@]}"
    python3 -B Tests/ApronReaction.py "$film" "$w/playback"
fi
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/ApronExport.cpp -o "$d/ApronExport"
    for plan in 1 2 3 4; do
        "$d/ApronExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 4)
    "${render[@]}" --apron 1 --times 1.2 3.6 5.92 8.35 8.94 9.45 10.11 12.46 15.34 17.15 18.40 19.08 20.39 21.88 21.93 22.38 25.34 27.94 29.44 32.35 34.81 37.35 39.42 41.95 44.20
    "${render[@]}" --apron 4 --times 9.25 10.65 19.54 20.62 21.1 23.94 32.42
    "${render[@]}" --apron 1 --bare --times 1.2 9.45 19.08
    python3 -B Tests/ApronFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{ApronExport,parts73.txt,apron1_*.p35} "$film/"
        "${cc[@]}" Tests/ApronClip.cpp "$src/PosadkaMaster.cpp" -o "$w/ApronClip"
        "$w/ApronClip" "$track" > "$film/apron.s16"
        mapfile -t times < <(python3 -c 'print(*(s+i/20 for s,n in [(8,48),(18,24),(21.6,30),(38.85,30)] for i in range(n)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --apron 1 --times "${times[@]}"
        bash Tests/ApronClip.sh "$film" "$w/Apron.mp4"
    fi
fi
