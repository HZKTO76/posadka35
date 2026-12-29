#!/usr/bin/env bash
# Run from unreal/. Use RENDER=1 for the matched Blender captures.
set -euo pipefail
export PYTHONPATH=Content/Python/Kasper:Tests PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
d=Saved/KasperTest
mkdir -p "$d"
python3 -m unittest discover -s Tests -p 'Kasper*Test.py' -v
python3 Tests/KasperGroomTest.py --contacts
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/Kasper"
for name in Before Finish; do
    data=$d/$name
    flags=()
    if [[ $name == Before ]]; then flags=(--reference); fi
    python3 Content/Python/Kasper/KasperBake.py --out "$data" "${flags[@]}"
    "$d/Kasper" "$data/runtime/kasper.rig" "$data"
    if [[ ${RENDER:-0} == 1 ]]; then
        film=()
        if [[ $name == Finish ]]; then film=(--tear-film); fi
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperPreview.py -- \
          "$data" "$data" "${data}Frames" --samples 36 "${film[@]}"
    fi
done
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/KasperBoard.py "$d/Before" "$d/Finish" "$d/Pairs"
fi
