#!/usr/bin/env bash
# Run from unreal/. RENDER=1 adds the 12 matched Cycles comparisons.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperNeckTest.XXXXXXXX")
echo "Output $d"
mkdir "$d/Pairs" "$d/src" "$d/end"
base=90001d10856fb052d5b0758901c32b8e0508b1b9
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/KasperFocus.cpp -o "$d/KasperFocus"
# The moving eyelid fit adds four P35H vertices. Keep the garment-only
# comparison on its original exports, including the previous blink normals.
git archive 2d291b3fde7fdf1d11a2fc6e6e6bf9d44a265e84 Content/Python/Kasper | tar -xf - -C "$d/end"
for name in Before After; do
    code=$d/end/Content/Python/Kasper
    if [[ $name == Before ]]; then code=$d/src/$code; fi
    m=$d/$name
    python3 "$code/KasperBake.py" --seated --out "$m"
    "$d/KasperFocus" "$m/runtime/kasper.rig" "$m.gaze" "$m/neutral.bin"
    if [[ ${RENDER:-0} == 1 ]]; then
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperNeckPreview.py -- \
            "$m" "$m" "${m}Frames" --samples 28
    fi
done
# Keep the grey outfit, seated pose and the shared skin textures unchanged.
for q in kasper_melange.json runtime/kasper_melange.rig runtime/kasper_seated.pose \
         kasper/face{,_n,_r}.png kasper/melange/body{,_n}.png; do
    cmp "$d/Before/$q" "$d/After/$q"
    echo "Identical $q"
done
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Pairs" --fit neck
fi
python3 Tests/KasperNeckScan.py "$d" "$d/Pairs"
