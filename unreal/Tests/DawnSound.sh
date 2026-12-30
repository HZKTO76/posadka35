#!/usr/bin/env bash
# CLIPS=1 даёт один маленький пример всех событий по порядку из CSV.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/DawnSound.cpp -o "$out/DawnSound"
"$out/DawnSound" > "$out/dawn-sound.csv"
for bad in -1 8 0xA 5.1; do
    if "$out/DawnSound" "$bad" >/dev/null; then exit 1; fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    for event in {0..7}; do "$out/DawnSound" "$event"; done | \
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
            -b:a 42k -movflags +faststart "$out/dawn-sound.m4a"
    ffmpeg -v error -xerror -i "$out/dawn-sound.m4a" -f null -
fi
