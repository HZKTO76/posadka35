#!/usr/bin/env bash
# Run on the output folder of KasperNeckRun.sh. Keep the camera-focused poses intact.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=${1:?Pass the output directory of KasperNeckRun.sh}
mkdir -p "$d/Stand"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/Kasper"
for name in Before After; do
    "$d/Kasper" "$d/$name/runtime/kasper.rig" "$d/Stand" "$d/$name.bin"
done
python3 Tests/KasperContactScan.py "$d" "$d/Pairs/Blink.csv"
python3 Tests/KasperBlinkNormals.py "$d" "$d/Pairs/Normals.csv"
