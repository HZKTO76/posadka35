#!/usr/bin/env bash
# From unreal/ after TyreFlex, with the four stock Samara and Niva MT P35Ms.
# Recreate the same release/landing sequence independently of the UE editor.
set -euo pipefail
cd "$(dirname "$0")/.."
flex=${1:?TyreFlex directory}
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
d=$(mktemp -d Saved/TrailWall.XXXXXX)
echo "$d"
mkdir -p "$d/old"
git -C .. archive 4d66865:unreal Tests/CordCut.cpp Source | tar -xf - -C "$d/old"
PYTHONPATH="$PWD/Tests${PYTHONPATH:+:$PYTHONPATH}" python3 - "$d" <<'PY'
from pathlib import Path
import sys
import BankCapture as bank
bank.guard(Path(sys.argv[1]), bank.source(Path('Source/Posadka35/PosadkaCar.cpp')))
PY
flags=(-std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic)
"${CXX:-g++}" "${flags[@]}" "$d/old/Tests/CordCut.cpp" -o "$d/before"
"${CXX:-g++}" "${flags[@]}" Tests/CordCut.cpp -o "$d/after"
"${CXX:-g++}" "${flags[@]}" Tests/RingOrder.cpp -o "$d/order"
"$d/order" "$flex" --trail > "$d/order.csv"
for version in before after; do
    for name in stock_{samara,niva_trail}_tyre_{l,r}; do
        "$d/$version" "$flex" "$d/$version-cut" 0 1 "$name" --heel
    done
    python3 Tests/TrailCrest.py "$d/$version-cut" "$d/guard.csv" > "$d/$version-crest.csv"
done
python3 Tests/TrailDepth.py "$d/after-cut" "$d/guard.csv" --before "$d/before-cut" \
    --out "$d/depth.csv" --details "$d/hits.csv" --check --limit-mm .035
python3 Tests/TrailPose.py "$d/guard.csv" "$d/before-cut" "$d/after-cut" "$d/view"
python3 Tests/TrailSeam.py "$flex" "$d/after" --sweep > "$d/seam.csv"
git show 899857c:unreal/Content/Python/make_materials.py > "$d/rebound.py"
for test in SidewallContact SidewallRoll SidewallCross; do
    python3 "Tests/$test.py" "$d/after-cut" "$d/guard.csv" "$d/rebound.py" "$d/$test.csv"
done
echo "MT sidewall OK   $d"
