#!/usr/bin/env bash
# Из unreal после RestoreData. Нужны NumPy, SciPy и история до 9088b24.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/StampCheck.XXXXXX)
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
flags=(-std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic)
build() { "${CXX:-g++}" "${flags[@]}" "$@"; }
mkdir -p "$q"/{before,after,old}
git archive 9088b244c0a29d5b942e961d151c2e0492575d9a Source/Posadka35 Source/PosadkaBake/Private \
    Tests/{WheelTrim,NivaTyre,TyreFlex}.cpp | tar -x -C "$q/old"
bake() {
    local root=$1 dest=$2
    for tool in WheelTrim NivaTyre TyreFlex; do
        build "$root/Tests/$tool.cpp" -o "$dest/$tool"
    done
    "$dest/WheelTrim" Content/PosadkaData "$dest/stock" --stock-only
    "$dest/NivaTyre" "$dest/stock" "$dest/stock"
    "$dest/TyreFlex" "$dest/stock" "$dest/flex" > "$dest/Flex.csv"
}
bake "$q/old" "$q/before"
bake . "$q/after"
build Tests/CordCut.cpp -o "$q/CordCut"
python3 Tests/TyreStamp.py "$q/CordCut" "$q/before/flex" "$q/after/flex" "$q/angles"
echo "TyreStamp OK   $q"
