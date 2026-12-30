#!/usr/bin/env bash
# From unreal/. No live campaign or engine required. Use writable output, not the game data folder.
set -euo pipefail
out=${1:?Usage: bash Tests/Finale.sh results}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for test in Projector SideJob Waybill EndingPaths ReceiptLines ThirdChair FinaleAudio; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
    args=()
    if [[ $test == FinaleAudio ]]; then args=("$out"); fi
    "$out/$test" "${args[@]}" | tee "$out/$test.csv"
done
"$out/ReceiptLines" --csv > "$out/ReceiptScenes.csv"
bash Tests/StorySheets.sh "$out/images"
python3 -B Tests/ProjectorHud.py "$out" --check
bash Tests/DuoSave/run.sh "$out/saves"
