#!/usr/bin/env bash
# Из unreal/ со штатными шинами из check_tyre_stamp.sh либо архива FinalQA.
set -euo pipefail
cd "$(dirname "$0")/.."
input=${1:?Укажите каталог с 16 P35M шин после TyreFlex}
mkdir -p Saved
q=$(mktemp -d Saved/TornContact.XXXXXX)
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
flags=(-std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic)
python3 Tests/PlaneProbe.py > "$q/plane.csv"
python3 Tests/ReleaseActor.py --poses > "$q/poses.csv"
"${CXX:-g++}" "${flags[@]}" Tests/CordCut.cpp -o "$q/Cord"
mkdir "$q/cut"
for mesh in "$input"/stock_*_tyre_[lr].p35; do
    name=$(basename "$mesh" .p35)
    "$q/Cord" "$input" "$q/cut" 0 1 "$name" > "$q/$name.csv"
done
python3 Tests/TornContact.py "$q/cut" "$q/poses.csv" > "$q/seats.csv"
python3 Tests/SlopeProbe.py "$q" --partial > "$q/grade.csv"
python3 Tests/FittingGraph.py
if [[ -n ${DXC:-} ]]; then
    python3 Tests/TyreShader.py "$DXC" > "$q/dxc.log"
else
    echo "DXC not requested. Set DXC to the compiler path to check HLSL."
fi
echo "TornContact OK   $q"
