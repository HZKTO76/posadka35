#!/usr/bin/env bash
# Из unreal/ — bash Tests/check_wheel_support.sh [--baseline]
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/WheelSupport.XXXXXX)
echo "$q"
flags=(-std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic -O3)
if [[ ${SANITIZE:-0} == 1 ]];then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
check_support() {
    local tests=$1 dest=$2 name
    shift 2
    for name in WheelSupport WheelLanding;do
        "${CXX:-g++}" "${flags[@]}" "$tests/$name.cpp" -o "$dest/$name"
        "$dest/$name" "$@" > "$dest/$name.csv"
    done
    "$dest/WheelLanding" --trace > "$dest/VAZ2114.csv"
}
check_support Tests "$q"
"${CXX:-g++}" "${flags[@]}" Tests/WheelReach.cpp -o "$q/WheelReach"
"$q/WheelReach"
if [[ ${1:-} == --baseline ]];then
    mkdir -p "$q/old/Tests"
    git archive fbb6122f8fbeceff7e878b3a702ed4f2f11dbab4 Source/Posadka35 Tests/BeadRig.h | tar -x -C "$q/old"
    cp Tests/{WheelSupport,WheelLanding}.cpp "$q/old/Tests/"
    check_support "$q/old/Tests" "$q/old" --report
    awk -F, 'NR>1{bad+=$5+$6}END{exit !(NR==481 && bad==13440)}' "$q/old/WheelSupport.csv"
    awk -F, 'NR>1 && $4>0{bad++}END{exit !(NR==193 && bad==192)}' "$q/old/WheelLanding.csv"
fi
echo "WheelSupport OK   $q"
