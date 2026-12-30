#!/usr/bin/env bash
# Из unreal/. FairSound 4 > relay.s16le, 48 кГц, стерео.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/FairSound.cpp -o "$out/FairSound"
"$out/FairSound" > "$out/fair-sound.csv"
for bad in -1 9 0xA 5.1; do
    if "$out/FairSound" "$bad" >/dev/null; then exit 1; fi
done
cmp <("$out/FairSound" 4) <("$out/FairSound" Relay)
if [[ ${CLIPS:-0} == 1 ]]; then
    for event in {0..8}; do "$out/FairSound" "$event"; done | \
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
            -b:a 46k -movflags +faststart "$out/fair-sound.m4a"
    ffmpeg -v error -xerror -i "$out/fair-sound.m4a" -f null -
fi
