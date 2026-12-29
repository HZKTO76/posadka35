#!/usr/bin/env bash
# From unreal/. RENDER=1 also captures 11 pairs with Blender 4.3.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
mkdir -p Saved
d=$(mktemp -d Saved/KasperMelangeTest.XXXXXXXX)
echo "Output $d"
mkdir "$d/Pairs" "$d/source"
rev=08cc30762bd10f51fdde31c79e581f09c5350ebc
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/source"
PYTHONPATH=Content/Python/Kasper:Tests python3 -m unittest -v KasperGatherTest KasperMelangeTest \
    KasperTrimTest KasperWardrobeTest KasperOutfitTest
python3 "$d/source/Content/Python/Kasper/KasperBake.py" --out "$d/Before"
python3 Content/Python/Kasper/KasperBake.py --melange --out "$d/Game"
python3 Tests/KasperOutfit.py "$d/Game" "$d/After"
for file in kasper.json runtime/kasper.rig kasper/{body,body_n,face,face_n,face_r}.png; do
    cmp "$d/Before/$file" "$d/Game/$file"
done
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
"${CXX:-g++}" "${flags[@]}" Tests/Kasper.cpp -o "$d/read"
"${CXX:-g++}" "${flags[@]}" Tests/KasperGaze.cpp -o "$d/gaze"
for name in Before After; do
    model=$d/$name
    "$d/read" "$model/runtime/kasper.rig" "$model"
    "$d/gaze" "$model/runtime/kasper.rig" "$model.gaze" | tee "$model.gaze.log"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperMelangePreview.py -- \
            "$model" "$model" "${model}Frames" --samples 36
    fi
done
cmp "$d/Before.gaze" "$d/After.gaze"
python3 Tests/KasperFaceMetrics.py "$d/Before" "$d/After" "$d/Pairs/Metrics.json"
python3 Tests/KasperGaze.py "$d" "$d/Pairs/Gaze.csv"
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit melange
fi
