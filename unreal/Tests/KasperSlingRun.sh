#!/usr/bin/env bash
# From unreal/. Bake each revision independently. RENDER=1 also checks 11 cameras/light rigs.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
d=Saved/KasperSlingTest
rev=b5137223d920f9d30772181abf591ba7cd5fa868
# Compare the original clothing change even after later face changes.
fitted=2f1e0d6a100a75edee57db740daf538ea939375b
mkdir -p "$d/src" "$d/fitted" "$d/Pairs"
git archive "$fitted" Content/Python/Kasper | tar -xf - -C "$d/fitted"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/read"
PYTHONPATH="$d/fitted/Content/Python/Kasper:Tests" python3 -m unittest -v KasperDrapeTest KasperCurbTest KasperWebbingTest \
    KasperSlingTest KasperPouchTest
for name in Before After; do
    path=$d/fitted/Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/Content/Python/Kasper; fi
    model=$d/$name
    python3 "$path/KasperBake.py" --out "$model"
    "$d/read" "$model/runtime/kasper.rig" "$model"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperSlingPreview.py -- \
            "$model" "$model" "${model}Frames" --samples 36
        ln -sfn "$name" "${model}Light"
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperSlingPreview.py -- \
            "$model" "$model" "${model}LightFrames" --lighting --samples 48
    fi
done
python3 Tests/KasperSlingAudit.py "$d/Before" "$d/After" "$d/Pairs/Metrics.json"
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit sling
    python3 Tests/KasperBoard.py "$d/BeforeLight" "$d/AfterLight" "$d/Pairs/Light" --fit sling-light
fi
