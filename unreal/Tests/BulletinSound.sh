#!/usr/bin/env bash
# Только три дубля для сравнения со сдвигом, в точке совпадения и в повторе.
set -euo pipefail
out=${1:?Expected a directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    Tests/BulletinSound.cpp -o "$out/BulletinSound"
"$out/BulletinSound" > "$out/bulletin-sound.csv"
for bad in -1 9 0xA 5.1; do
    if "$out/BulletinSound" "$bad" >/dev/null; then exit 1; fi
done
for bad in -7 7 -2m +3; do
    if "$out/BulletinSound" 3 "$bad" >/dev/null; then exit 1; fi
done
if [[ ${CLIPS:-0} == 1 ]]; then
    {
        "$out/BulletinSound" 3 3
        "$out/BulletinSound" 3 0
        "$out/BulletinSound" 2
    } | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 -ar 32000 -c:a aac \
        -b:a 52k -movflags +faststart "$out/bulletin-sound.m4a"
    ffmpeg -v error -xerror -i "$out/bulletin-sound.m4a" -f null -
fi
