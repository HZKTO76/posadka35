#!/usr/bin/env bash
# Запуск из unreal/. UE не требуется. Рендер с CLIPS=1 требует мастер r02 и bpy.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/OpenAirCheck}
utug=${3:-$data}
song=${4:-Content/PosadkaStory/Music/r02.mp3}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/openair-runs.csv" "$w/chapters/openair-trip.csv" "$w/"
python3 -B Tests/OpenAirTrip.py "$w/openair-trip.csv"
sed '/^#include/d' "$src/PosadkaChapterSound.cpp" > "$w/ChapterAudio.inl"
"${cc[@]}" Tests/ChapterAudio.cpp "$src/PosadkaMaster.cpp" -o "$w/ChapterAudio"
"$w/ChapterAudio"
bash Tests/StarletWorld.sh "$w" --openair
bash Tests/DawnDirections.sh "$w" OpenAir
"${cc[@]}" Tests/OpenAirFocus.cpp -o "$w/OpenAirFocus"
"$w/OpenAirFocus" "$data" "$utug"
"${cc[@]}" Tests/OpenAirVoice.cpp "$src/PosadkaMaster.cpp" -o "$w/OpenAirVoice"
"$w/OpenAirVoice"
if [[ -d Content/PosadkaStory/Voices/48 ]]; then
    "$w/OpenAirVoice" Content/PosadkaStory/Voices
fi
for name in Set Lines Cast Paths; do
    args=()
    if [[ $name == Cast ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/OpenAir$name.cpp" -o "$w/OpenAir$name"
    "$w/OpenAir$name" "${args[@]}" > "$w/openair-${name,,}.csv"
done
cmp "$w/openair-lines.csv" Docs/Handoff/OpenAir/openair-lines.csv
for name in Sound Dub; do
    "${cc[@]}" "Tests/OpenAir$name.cpp" "$src/PosadkaMaster.cpp" -o "$w/OpenAir$name"
    "$w/OpenAir$name" > "$w/openair-${name,,}-dry.csv"
    if [[ -s "$song" ]]; then
        "$w/OpenAir$name" "$song" > "$w/openair-${name,,}.csv"
    elif [[ $# -ge 4 || ${CLIPS:-0} == 1 ]]; then
        echo "Не найден мастер $song" >&2
        exit 1
    fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/OpenAirExport.cpp "$src/PosadkaMaster.cpp" -o "$q/OpenAirExport"
    "$q/OpenAirExport" "$data" "$utug" "$q" 1 -1 "$song" Content/PosadkaStory/Voices/48 > "$q/openair-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --openair)
    "${view[@]}" 2 --times 1 13.5 21.5
    for i in 1.00 13.50 21.50; do cp "$q/t$i.jpg" "$q/solo$i.jpg"; done
    "${view[@]}" 1 --times 1 3 5 7.5 11.55 13.5 19.5 25.5
    "${view[@]}" 1 --sequence
    python3 -B Tests/OpenAirClip.py "$q" "$w"
fi
