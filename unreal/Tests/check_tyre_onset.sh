#!/usr/bin/env bash
# Из unreal/ с четырьмя штатными шинами samara и niva_trail из TyreFlex.
set -euo pipefail
cd "$(dirname "$0")/.."
input=${1:?Укажите каталог штатных P35M шин после TyreFlex}
mkdir -p Saved
q=$(mktemp -d Saved/Onset.XXXXXX)
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
flags=(-std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic)
python3 Tests/PlaneProbe.py > "$q/plane.csv"
python3 Tests/TyreOnset.py > "$q/after.csv"
"${CXX:-g++}" "${flags[@]}" Tests/CordCut.cpp -o "$q/Cord"
for name in stock_{samara,niva_trail}_tyre_{l,r}; do
    "$q/Cord" "$input" "$q/before" 0 1 "$name" --before-heel > "$q/$name-original.csv"
    "$q/Cord" "$input" "$q/cut" 0 1 "$name" --heel > "$q/$name.csv"
done
python3 Tests/HeelContact.py "$q" > "$q/seat.csv"
echo "Onset OK   $q"
