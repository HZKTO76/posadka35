#!/usr/bin/env bash
# Из unreal/. Путь PosadkaData для совместимости с общим прогоном.
set -euo pipefail
data=${1:?Expected PosadkaData}
out=${2:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/BeatSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/BeatSound"
music=Content/PosadkaStory/Music/r02.mp3
if [[ ! -f "$music" ]]; then music="$data/../PosadkaStory/Music/r02.mp3"; fi
"$out/BeatSound" "$music" > "$out/beat-sound.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    for name in private18 duet18 miss18 crowd18 solo18 dry18; do
        clip="$out/$name.m4a"
        "$out/BeatSound" "$music" "$name" | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$clip"
        ffmpeg -v error -xerror -i "$clip" -f null -
    done
fi
