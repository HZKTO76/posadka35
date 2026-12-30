#!/usr/bin/env bash
# Запуск из unreal/. StepsSound 9 > duet.s16le, 48 кГц, стерео.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/StepsSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/StepsSound"
"$out/StepsSound" > "$out/steps-sound.csv"
for bad in -1 12 0xA 5.1; do
    if "$out/StepsSound" "$bad" >/dev/null; then exit 1; fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    for event in {0..11}; do "$out/StepsSound" "$event"; done | \
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
            -b:a 46k -movflags +faststart "$out/steps-sound.m4a"
    ffmpeg -v error -xerror -i "$out/steps-sound.m4a" -f null -
fi
