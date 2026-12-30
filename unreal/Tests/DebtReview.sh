#!/usr/bin/env bash
# From unreal/ after RestoreData: bash Tests/DebtReview.sh Content/PosadkaData Saved/Debt
set -euo pipefail
data=${1:?path to PosadkaData}
out=${2:?scratch directory}
mkdir -p "$out"
sed '/^#include/d' Source/Posadka35/PosadkaChapterSound.cpp > "$out/ChapterAudio.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/DebtSound.cpp -o "$out/Sound"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -ISource/Posadka35 Tests/ChapterAudio.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/Audio"
"$out/Audio"
"$out/Sound" "$out/garage.raw" "$out/station.raw" "$out/ident.raw" > "$out/sound.csv"
"${CXX:-c++}" -std=c++20 "${opts[@]}" -UNDEBUG Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/DebtRoute.py "$data" "$out" --ground "$out/TrafficGround"
bash Tests/FirstStage/run.sh "$out/stage"
bash Tests/Chapters.sh "$out/chapters"
if [[ ${CLIPS:-0} == 1 ]]; then
    for cue in garage station ident; do
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i "$out/$cue.raw" \
            -c:a aac -b:a 72k -movflags faststart "$out/$cue.m4a"
        ffmpeg -v error -i "$out/$cue.m4a" -f null -
    done
fi
