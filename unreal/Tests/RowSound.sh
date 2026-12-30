#!/usr/bin/env bash
# Из unreal/. CLIPS=1 пишет AAC без промежуточных файлов PCM.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/RowSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/RowSound"
music=Content/PosadkaStory/Music/r02.mp3
"$out/RowSound" "$music" > "$out/row-sound.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    for name in mix13 refusal13 speaker14 private14 record14; do
        clip="$out/$name.m4a"
        "$out/RowSound" "$music" "$name" | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$clip"
        ffmpeg -v error -xerror -i "$clip" -f null -
    done
fi
