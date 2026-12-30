#!/usr/bin/env bash
# CLIPS=1 также пишет небольшие примеры AAC прямо из PCM без промежуточного WAV.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/SmokeSound.cpp -o "$out/SmokeSound"
"$out/SmokeSound" > "$out/smoke-sound.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    for name in ring roma neighbours bag fire signal cough safe ward; do
        clip="$out/$name.m4a"
        "$out/SmokeSound" "$name" | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$clip"
        ffmpeg -v error -xerror -i "$clip" -f null -
    done
fi
