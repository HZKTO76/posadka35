#!/usr/bin/env bash
# Run from unreal/. No files in Content/PosadkaData are changed.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/KasperContactTest
rev=1652dc4706df56c9c27da10705c7955c046e5769
mkdir -p "$d/src" "$d/Pairs"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/read"
for name in Before After; do
    path=Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/$path; fi
    model=$d/$name
    python3 "$path/KasperBake.py" --out "$model"
    "$d/read" "$model/runtime/kasper.rig" "$model" "$model.bin"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperContactPreview.py -- \
            "$model" "$model" "${model}Frames" --samples 48
    fi
done
python3 Tests/KasperFaceMetrics.py "$d/Before" "$d/After" "$d/Pairs/Metrics.json"
python3 Tests/KasperContactScan.py "$d" "$d/Pairs/Blink.csv"
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit contact
fi
