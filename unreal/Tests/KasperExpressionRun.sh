#!/usr/bin/env bash
# Run from unreal/. RENDER=1 includes 12 matched views and paired boards.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
d=Saved/KasperExpressionTest
rev=2f1e0d6a100a75edee57db740daf538ea939375b
mkdir -p "$d/src" "$d/Pairs"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
"${CXX:-g++}" "${flags[@]}" Tests/Kasper.cpp -o "$d/read"
"${CXX:-g++}" "${flags[@]}" Tests/KasperGaze.cpp -o "$d/gaze"
PYTHONPATH=Content/Python/Kasper:Tests python3 -m unittest -v KasperExpressionTest KasperCheeksTest KasperChinTest \
    KasperWhiskerTest KasperSweepTest
for name in Before After; do
    path=Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/$path; fi
    model=$d/$name
    python3 "$path/KasperBake.py" --out "$model"
    "$d/read" "$model/runtime/kasper.rig" "$model" "$model.bin"
    "$d/gaze" "$model/runtime/kasper.rig" "$model.gaze"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperExpressionPreview.py -- \
            "$model" "$model" "${model}Frames" --samples 48
        ln -sfn "$name" "${model}Light"
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperSlingPreview.py -- \
            "$model" "$model" "${model}LightFrames" --lighting --samples 48
    fi
done
python3 Tests/KasperFaceMetrics.py "$d/Before" "$d/After" "$d/Pairs/Metrics.json"
python3 Tests/KasperGaze.py "$d" "$d/Pairs/Gaze.csv"
python3 Tests/KasperContactScan.py "$d" "$d/Pairs/Blink.csv"
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit expression
    python3 Tests/KasperBoard.py "$d/BeforeLight" "$d/AfterLight" "$d/Pairs/Light" --fit expression-light
fi
