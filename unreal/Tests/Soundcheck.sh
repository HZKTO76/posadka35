#!/usr/bin/env bash
# From unreal/. CLIPS=1 writes a matched pair from the same cassette take.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/Soundcheck.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/Soundcheck"
paths=()
if [[ ${CLIPS:-0} == 1 ]]; then paths=("$out/hit.raw" "$out/miss.raw"); fi
"$out/Soundcheck" Content/PosadkaStory/Music/r02.mp3 "${paths[@]}" > "$out/soundcheck.csv"
for path in "${paths[@]}"; do
    clip="${path%.raw}.m4a"
    ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i "$path" -ar 32000 -c:a aac -b:a 42k -movflags +faststart "$clip"
    ffmpeg -v error -xerror -i "$clip" -f null -
done
