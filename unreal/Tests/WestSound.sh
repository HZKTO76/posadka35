#!/usr/bin/env bash
# Малый AAC через трубу, без сохранения исходного звука на диске.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/WestSound.cpp -o "$out/WestSound"
"$out/WestSound" > "$out/west-sound.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    "$out/WestSound" preview22 | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
        -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$out/preview22.m4a"
    ffmpeg -v error -xerror -i "$out/preview22.m4a" -f null -
fi
