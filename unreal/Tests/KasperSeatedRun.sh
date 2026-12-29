#!/usr/bin/env bash
# Run from unreal/. RENDER=1 adds twelve paired views in Blender Cycles.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
mkdir -p Saved
d=$(mktemp -d Saved/KasperSeatedTest.XXXXXXXX)
echo "Output $d"
mkdir "$d/Pairs"
PYTHONPATH=Content/Python/Kasper:Tests python3 -m unittest -v KasperLapTest KasperForearmsTest \
    KasperSeatTest KasperSeatScanTest KasperOutfitTest
python3 Content/Python/Kasper/KasperBake.py --seated --out "$d/Game"
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
"${CXX:-g++}" "${flags[@]}" Tests/Kasper.cpp -o "$d/read"
"${CXX:-g++}" "${flags[@]}" Tests/KasperSeat.cpp -o "$d/check"
for name in Before After; do
    model=$d/$name
    python3 Tests/KasperOutfit.py "$d/Game" "$model"
    pose=()
    if [[ $name == After ]]; then
        cp "$d/Game/runtime/kasper_seated.pose" "$model/runtime/"
        pose=(--seated "$model/runtime/kasper_seated.pose")
        "$d/check" "$model/runtime/kasper.rig" "$model/runtime/kasper_seated.pose"
    fi
    "$d/read" "$model/runtime/kasper.rig" "$model" "${pose[@]}"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperSeatedPreview.py -- \
            "$model" "$model" "${model}Frames" --samples 36 --tear-film
    fi
done
python3 Tests/KasperSeatScan.py "$d/Before" "$d/After" "$d/Pairs/Seat.json" --check
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit seated
    python3 Tests/KasperSeatProjection.py "$d/Before" "$d/After" "$d/Pairs"
fi
