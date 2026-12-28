#!/usr/bin/env bash
# Из unreal/ с четырьмя P35M samara и niva_trail после TyreFlex.
set -euo pipefail
cd "$(dirname "$0")/.."
input=${1:?Укажите каталог штатных P35M шин после TyreFlex}
mkdir -p Saved
q=$(mktemp -d Saved/Partial.XXXXXX)
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
python3 Tests/TyreOnset.py --partial > "$q/poses.csv"
"${CXX:-g++}" -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/CordCut.cpp -o "$q/Cord"
for id in 3 17; do
    name=samara
    if [[ $id == 17 ]]; then name=niva_trail; fi
    tear=$(awk -F, -v id="$id" '$1 == id {print $21; exit}' "$q/poses.csv")
    for side in l r; do
        part=stock_${name}_tyre_${side}
        "$q/Cord" "$input" "$q" 0 "$tear" "$part" --heel > "$q/$part.csv"
    done
done
python3 Tests/PartialContact.py "$q" > "$q/surface.csv"
echo "PartialContact OK   $q"
