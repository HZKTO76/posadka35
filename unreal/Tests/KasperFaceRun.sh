#!/usr/bin/env bash
# From unreal/. Rebuild both P35H versions and verify the captures independently.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/KasperFaceTest
rev=b4685494372e840f3cd2c68a2af46e85535e008e
mkdir -p "$d/src"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/read"
for name in Before After; do
    path=Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/$path; fi
    model=$d/$name
    python3 "$path/KasperBake.py" --out "$model"
    "$d/read" "$model/runtime/kasper.rig" "$model"
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperPreview.py -- \
        "$model" "$model" "${model}Frames" --samples 36
    ln -sfn "$name" "${model}Light"
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperFacePreview.py -- \
        "$model" "$model" "${model}LightFrames" --samples 48
done
python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit face
python3 Tests/KasperBoard.py "$d/BeforeLight" "$d/AfterLight" "$d/Pairs/Light" --fit light
python3 Tests/KasperFaceMetrics.py "$d/Before" "$d/After" "$d/Pairs/Metrics.json"
