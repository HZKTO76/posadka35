#!/usr/bin/env bash
# From unreal/. Pass the prepared Melange P35H rig, then a scratch directory.
set -euo pipefail
rig=${1:?Expected runtime/kasper_melange.rig}
out=${2:?Expected an output directory}
src=Source/Posadka35
mkdir -p "$out"
sed -E '/^#(include|pragma)/d' "$src/PosadkaRigStreams.h" "$src/PosadkaRescueStage.cpp" > "$out/Stage.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" "$(dirname "$0")/Mimic.cpp" -o "$out/stage"
"$out/stage" "$rig" | tee "$out/stage.csv"
