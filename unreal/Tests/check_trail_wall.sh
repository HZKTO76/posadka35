#!/usr/bin/env bash
# From unreal/ after WheelTrim, with stock_steel and stock_samara P35Ms.
# Recreate the same release/landing sequence independently of the UE editor.
set -euo pipefail
cd "$(dirname "$0")/.."
stock=${1:?WheelTrim stock directory}
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
d=$(mktemp -d "${P35_TEST_ROOT:-Saved}/TrailWall.XXXXXX")
echo "$d"
mkdir -p "$d/old"
git -C .. archive 4d66865:unreal Tests/CordCut.cpp Tests/NivaTyre.cpp Source | tar -xf - -C "$d/old"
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
"${CXX:-g++}" "${flags[@]}" Tests/TyreFlex.cpp -o "$d/flex"
for version in before after; do
    root=.
    if [[ $version == before ]]; then root=$d/old; fi
    "${CXX:-g++}" "${flags[@]}" "$root/Tests/NivaTyre.cpp" -o "$d/$version-mt"
    "$d/$version-mt" "$d/$version-stock" "$stock"
    cp "$stock"/stock_samara_tyre_{l,r}.p35 "$d/$version-stock/"
    flex=$d/$version-flex
    "$d/flex" "$d/$version-stock" "$flex"
    for name in stock_{samara,niva_trail}_tyre_{l,r}; do
        "$d/$version" "$flex" "$d/$version-cut" 0 1 "$name" --heel
    done
    python3 Tests/TrailCrest.py "$d/$version-cut" "$d/guard.csv" > "$d/$version-crest.csv"
done
flex=$d/after-flex
"$d/order" "$flex" --trail > "$d/order.csv"
python3 Tests/CasingWrap.py "$flex" "$d/after" --trail > "$d/wrap.csv"
python3 Tests/TrailDepth.py "$d/after-cut" "$d/guard.csv" --before "$d/before-cut" \
    --out "$d/depth.csv" --details "$d/hits.csv" --check --limit-mm .001
python3 Tests/TrailMarks.py "$d/after-cut" "$d/guard.csv" --check > "$d/marks.csv"
python3 Tests/TrailPose.py "$d/guard.csv" "$d/before-cut" "$d/after-cut" "$d/view"
python3 Tests/TrailSeam.py "$flex" "$d/after" --sweep > "$d/seam.csv"
git show 899857c:unreal/Content/Python/make_materials.py > "$d/rebound.py"
for test in SidewallContact SidewallRoll SidewallCross; do
    python3 "Tests/$test.py" "$d/after-cut" "$d/guard.csv" "$d/rebound.py" "$d/$test.csv"
done
awk -F, 'NR>1 && $7 {exit 1} END {if (NR!=11) exit 1}' "$d/SidewallRoll.csv"
echo "MT sidewall OK   $d"
