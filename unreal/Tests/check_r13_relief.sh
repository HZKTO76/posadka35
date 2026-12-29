#!/usr/bin/env bash
# From unreal/. Pass the directory printed by Tests/check_trail_wall.sh.
# Compare two builders on the same flexed P35M input and live HLSL.
set -euo pipefail
cd "$(dirname "$0")/.."
trace=${1:?missing TrailWall directory}
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
d=$(mktemp -d "${P35_TEST_ROOT:-Saved}/R13Relief.XXXXXX")
echo "$d"
mkdir -p "$d/base"
git -C .. archive 55fc760:unreal Source Tests/CordCut.cpp Tests/CutStock.h | tar -xf - -C "$d/base"
cp Tests/CutBudget.cpp "$d/base/Tests/"
flags=(-std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic)
flex=$trace/after-flex
for version in before after; do
    root=.
    if [[ $version == before ]]; then root=$d/base; fi
    "${CXX:-g++}" "${flags[@]}" "$root/Tests/CordCut.cpp" -o "$d/cut-$version"
    "${CXX:-g++}" "${flags[@]}" "$root/Tests/CutBudget.cpp" -o "$d/cost-$version"
    for tyre in stock_{samara,niva_trail}_tyre_{l,r}; do
        "$d/cut-$version" "$flex" "$d/$version" 0 1 "$tyre" --heel
    done
done
for side in l r; do
    cmp "$d"/{before,after}/"stock_niva_trail_tyre_$side.p35"
done
for pass in 1 2 3 4; do
    order=(before after)
    if ((pass%2==0)); then order=(after before); fi
    for version in "${order[@]}"; do
        "$d/cost-$version" "$flex" samara 2 --heel > "$d/$version-$pass.csv"
    done
done
python3 - "$d" <<'PY'
import csv
from pathlib import Path
import sys
import numpy as np
d=Path(sys.argv[1])
with (d/'Cost.csv').open('w',newline='') as out:
    writer=csv.writer(out,lineterminator='\n')
    writer.writerow(['version','pass','groups','median_cpu_ms','p95_cpu_ms','max_vertices',
                     'max_faces','max_retained_bytes_per_mesh'])
    for v in ('before','after'):
        runs=[]
        for i in range(1,5):
            a=np.genfromtxt(d/f'{v}-{i}.csv',delimiter=',',skip_header=1,usecols=(4,6,7,8))
            if a.shape!=(96,4) or not np.isfinite(a).all() or a.min()<=0:
                raise ValueError('incomplete cut timings')
            runs.append(a)
        for label,a in enumerate([*runs,np.concatenate(runs)],1):
            times=np.percentile(a[:,0],[50,95])/1000
            writer.writerow([v,label if label<=4 else 'all',len(a),*times,*a[:,1:].max(0).astype(int)])
PY
cat "$d/Cost.csv"
python3 Tests/R13Relief.py "$d/before" "$d/after" "$trace/guard.csv" "$d"
python3 Tests/R13ReliefView.py prepare "$d/before" "$d/after" "$trace/guard.csv" "$d"
echo "R13 relief OK    $d"
