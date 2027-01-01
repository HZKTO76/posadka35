#!/usr/bin/env bash
# Из unreal/ после подготовки моделей. Вторую копию исходников не переключаем.
set -euo pipefail
out=${1:?bash Tests/StrideContact.sh output [PosadkaData [UtugData [--image]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
base=8ebfe2e34222e98e0e9900ec9249bde7ef2ecc22
src=Source/Posadka35
mkdir -p "$out/before" "$out/after"
git show "$base:unreal/$src/PosadkaPlant.h" > "$out/before/PosadkaPlant.h"
read -ra flags <<< "${FLAGS:--O2 -pipe}"
for version in before after; do
    dir="$out/$version"
    options=()
    if [[ $version == before ]]; then options=(--baseline); fi
    "${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG \
        -I"$dir" -I"$src" Tests/RunTurns.cpp -o "$dir/RunTurns"
    "$dir/RunTurns" "$data" "$utug" --air "${options[@]}" > "$dir/Air.csv"
    "$dir/RunTurns" "$data" "$utug" --weave "$dir/weave.bin" "${options[@]}" > "$dir/RunTurns.csv"
done
if [[ ${4:-} == --image ]]; then
    "${P35_BPY:-python3}" Tests/StrideView.py "$data" "$out"
fi
