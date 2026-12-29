#!/usr/bin/env bash
# From unreal/ after TyreFlex and Coachwork. See Docs/Handoff/ReliefCut.md.
set -euo pipefail
cd "$(dirname "$0")/.."
flex=${1:?TyreFlex output}
panels=${2:?Coachwork torp 3 panel directory}
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
d=$(mktemp -d Saved/ReliefCheck.XXXXXX)
echo "$d"
for test in CordCut RingOrder ArchMesh; do
    "${CXX:-c++}" -std=c++20 -O3 "Tests/$test.cpp" -o "$d/$test"
done
"$d/RingOrder" "$flex" > "$d/order.csv"
python3 Tests/LetterSeam.py "$flex" "$d/CordCut" --sweep > "$d/letters.csv"
python3 Tests/CasingWrap.py "$flex" "$d/CordCut" > "$d/wrap.csv"
python3 Tests/ReliefSpin.py "$flex" "$d/CordCut" --tips > "$d/tips.csv"
python3 Tests/ReliefSeam.py "$flex" "$d/CordCut" --tip > "$d/tip.csv"
python3 Tests/ReliefSeam.py "$flex" "$d/CordCut" --sweep > "$d/seams.csv"
python3 Tests/ReliefSpin.py "$flex" "$d/CordCut" > "$d/spin.csv"
runtime=Content/PosadkaData/runtime
git show a941380:unreal/Content/Python/make_materials.py > "$d/old.py"
python3 Tests/ArchContact.py "$runtime" > "$d/poses.csv"
python3 Tests/ArchSurface.py "$d/poses.csv" "$flex" "$d/CordCut" "$d/old.py" "$d/measure.csv" --stream |
    "$d/ArchMesh" "$runtime" "$panels" > "$d/pairs.csv"
awk -F, 'NR>1 && ($7 || $8) {exit 1} END {if (NR!=1441) exit 1}' "$d/pairs.csv"
# new_flips is the absolute count with the current shader, including turns
# that were already present in the control shader for the same geometry.
awk -F, 'NR>1 && $17 {exit 1} END {if (NR!=1441) exit 1}' "$d/measure.csv"
echo "Relief OK   $d"
