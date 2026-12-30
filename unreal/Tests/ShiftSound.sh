#!/usr/bin/env bash
# CLIPS=1 даёт один маленький пример всех событий по порядку из CSV.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/ShiftSound.cpp -o "$out/ShiftSound"
"$out/ShiftSound" > "$out/shift-sound.csv"
for bad in -1 10 0xA 5.1; do
    if "$out/ShiftSound" "$bad" >/dev/null; then exit 1; fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    for event in {0..9}; do "$out/ShiftSound" "$event"; done | \
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
            -b:a 42k -movflags +faststart "$out/shift-sound.m4a"
    ffmpeg -v error -xerror -i "$out/shift-sound.m4a" -f null -
fi
