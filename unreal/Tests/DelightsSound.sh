#!/usr/bin/env bash
# Запуск из unreal/. DelightsSound 4 25 > duet.s16le, 48 кГц, стерео.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/DelightsSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/DelightsSound"
"$out/DelightsSound" > "$out/delights-sound.csv"
for bad in -1 11 0xA 5.1; do
    if "$out/DelightsSound" "$bad" >/dev/null; then exit 1; fi
done
for mask in -1 64 1X ' ' 4294967296; do
    if "$out/DelightsSound" 4 "$mask" >/dev/null; then exit 1; fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    for event in {0..10}; do "$out/DelightsSound" "$event" 25; done | \
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
            -b:a 46k -movflags +faststart "$out/delights-sound.m4a"
    ffmpeg -v error -xerror -i "$out/delights-sound.m4a" -f null -
fi
