#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. FRAMES=1 для Blender, CLIP=1 для видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/CargoCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --cargo
    cp "$profile/cargo-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/cargo-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --cargo
bash Tests/DawnDirections.sh "$w" Cargo >/dev/null
for part in Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines72.json"); fi
    "${cc[@]}" "Tests/Cargo$part.cpp" -o "$w/Cargo$part"
    "$w/Cargo$part" "${args[@]}" > "$w/cargo-${part,,}.csv"
done
for file in cargo-lines.csv lines72.json; do cmp "$w/$file" "Docs/Handoff/Cargo/$file"; done
"${cc[@]}" Tests/CargoSet.cpp -o "$w/CargoSet"
"$w/CargoSet" "$data" "$utug" > "$w/cargo-rig.csv" 2> "$w/cargo-set.csv" || { cat "$w/cargo-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/CargoExport.cpp -o "$d/CargoExport"
    for plan in 1 2 3 4; do
        "$d/CargoExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 4)
    "${render[@]}" --cargo 1 --times 1.19 3.48 5.95 9.84 10.84 12.92 17.5 18.55 20.55 22.04 24.85 29.2 29.7 30.95 32.55 32.58 33.61 35.81 41.18 46.2
    "${render[@]}" --cargo 2 --times 13.12 18.56 20.56 29.35 33.19 36.22
    "${render[@]}" --cargo 1 --bare --times 1.19 5.95 18.55
    python3 -B Tests/CargoFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{CargoExport,parts72.txt,cargo1_*.p35} "$film/"
        "${cc[@]}" Tests/CargoClip.cpp -o "$w/CargoClip"
        "$w/CargoClip" > "$film/cargo.s16"
        mapfile -t times < <(python3 -c 'print(*(s+i/20 for s,n in [(18,24),(20,24),(32.25,48)] for i in range(n)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --cargo 1 --times "${times[@]}"
        bash Tests/CargoClip.sh "$film" "$w/Cargo.mp4"
    fi
fi
