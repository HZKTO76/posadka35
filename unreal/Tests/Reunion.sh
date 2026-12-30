#!/usr/bin/env bash
# From unreal/ after preparing the two P35H actors.
set -euo pipefail
out=${1:?Usage: bash Tests/Reunion.sh results [PosadkaData [UtugData]]}
data=${2:-Content/PosadkaData}
witness=${3:-"$data"}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for t in Reunion ReunionPose; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$t.cpp" -o "$out/$t"
done
"$out/Reunion" > "$out/life.csv"
"$out/ReunionPose" "$data" "$witness" > "$out/sweep.csv"
for t in ReunionAdapter FollowAdapter WalkerPair DuoSave; do
    bash "Tests/$t/run.sh" "$out/$t"
done
