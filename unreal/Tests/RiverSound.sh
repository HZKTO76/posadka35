#!/usr/bin/env bash
# CLIPS=1 также пишет небольшие примеры AAC прямо из PCM без промежуточного WAV.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/RiverSound.cpp -o "$out/RiverSound"
"$out/RiverSound" > "$out/river-sound.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    for name in weak cable start locker keys warning ambush tap; do
        clip="$out/$name.m4a"
        "$out/RiverSound" "$name" | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$clip"
        ffmpeg -v error -xerror -i "$clip" -f null -
    done
fi
