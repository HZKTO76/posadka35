#!/usr/bin/env bash
# Из unreal/ после RestoreData. Компилятор GCC или Clang с C++20.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/SideCheck.XXXXXX)
echo "$q"
flags=(-std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic -O3)
build() { "${CXX:-g++}" "${flags[@]}" "$@"; }
if [[ ${SANITIZE:-0} == 1 ]];then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
d=Content/PosadkaData
for f in SideKerb KerbPair KerbBoundary TyreCurb; do
    build Tests/"$f".cpp -o "$q/$f"
    "$q/$f" "$d" > "$q/$f.csv"
done
"$q/TyreCurb" "$d" --angles > "$q/Angles.csv"
"$q/TyreCurb" --rim > "$q/Edge.csv"
test "$(wc -l < "$q/KerbPair.csv")" -eq 23329
test "$(wc -l < "$q/KerbBoundary.csv")" -eq 5761
awk -F, 'NR>1 && $15>0 {hit++} END {exit !(NR==14401 && hit==11520)}' "$q/SideKerb.csv"
if [[ ${1:-} == --baseline ]];then
    mkdir -p "$q/old/Tests"
    git archive b28cfbe40525720e3a641b857e98148a5ed92f12 Source/Posadka35 Source/PosadkaBake/Private/P35Mesh.h Tests/{BeadRig.h,TyreCurb.cpp} | tar -x -C "$q/old"
    cp Tests/{SideKerb.cpp,StreetKerb.h} "$q/old/Tests/"
    build -DSIDE_BASELINE "$q/old/Tests/SideKerb.cpp" -o "$q/old/SideKerb"
    "$q/old/SideKerb" "$d" > "$q/old/SideKerb.csv"
    awk -F, 'NR>1 && $15!=0 {hit++} END {exit !(NR==14401 && !hit)}' "$q/old/SideKerb.csv"
    build "$q/old/Tests/TyreCurb.cpp" -o "$q/old/TyreCurb"
    "$q/old/TyreCurb" "$d" > "$q/old/TyreCurb.csv"
    "$q/old/TyreCurb" "$d" --angles > "$q/old/Angles.csv"
    "$q/old/TyreCurb" --rim > "$q/old/Edge.csv"
    for f in TyreCurb Angles Edge; do cmp "$q/$f.csv" "$q/old/$f.csv";done
fi
echo "SideKerb OK   $q"
