#!/usr/bin/env bash
# From unreal/. Build isolated P35H models without touching Content/PosadkaData.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/KasperFitTest
rev=191fa718f2ac8b523dddda2f6ce7ef0c42e4ce04
mkdir -p "$d/src"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/read"
for name in Before Finish; do
    path=Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/$path; fi
    python3 "$path/KasperBake.py" --out "$d/$name"
    "$d/read" "$d/$name/runtime/kasper.rig" "$d/$name"
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperFitPreview.py -- \
        "$d/$name" "$d/$name" "$d/${name}Frames" --views figure turn chest collar cuff grip standing
done
python3 Tests/KasperBoard.py "$d/Before" "$d/Finish" "$d/Pairs" --fit upper
