#!/usr/bin/env bash
# Из unreal. Для стенда с 24 машинами достаточно исходников и C++20.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/BeltCheck.XXXXXX)
echo "$q"
flags=(-std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic)
if [[ ${SANITIZE:-0} == 1 ]];then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
run() {
    local source=$1 name=$2
    shift 2
    "${CXX:-g++}" "${flags[@]}" "$source/Tests/BeltRelease.cpp" -o "$q/$name"
    "$q/$name" "$@" > "$q/$name.csv"
    "$q/$name" "$@" --trace > "$q/$name-2114.csv"
    test "$(wc -l < "$q/$name.csv")" -eq 289
}
run . after
if [[ ${1:-} == --baseline ]];then
    mkdir "$q/old"
    git archive 88c97017e5187b71d26da4e92c6c59b7efb402d2 Source/Posadka35 Tests/BeadRig.h | tar -x -C "$q/old"
    cp Tests/BeltRelease.cpp "$q/old/Tests/"
    run "$q/old" before --report
    python3 - "$q" <<'PY'
from pathlib import Path
import sys,csv
a,b=[list(csv.DictReader((Path(sys.argv[1])/f'{k}.csv').open())) for k in ('before','after')]
for x,y in zip(a,b):
    for key in ('id','side','wet','hz','grip0','grip_after','radius0_mm','radius_after_mm','drop_before_mm'):
        assert x[key]==y[key],(key,x,y)
    for key in ('max_drag_step','max_grip_step','max_radius_step_mm'):
        assert 0<float(y[key])<float(x[key]),(key,x,y)
for key in ('max_drag_step','max_grip_step','max_radius_step_mm'):
    print(key,*(max(float(r[key]) for r in s) for s in (a,b)))
PY
fi
echo "BeltRelease OK   $q"
