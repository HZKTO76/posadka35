#!/usr/bin/env bash
# From unreal/. Exercise the live UE-facing methods against analytic camera and input services.
set -euo pipefail
out=${1:?usage: bash Tests/ReunionAdapter/run.sh output-directory}
mkdir -p "$out"
{
    echo '#include "Stage.h"'
    # Keep the live gesture clock, paired target and release blend.
    sed -En '/^void UPosadkaHero::(PerformMoment|LookAtPartner|Advance|ShowForShot)\(/,/^}/p' Source/Posadka35/PosadkaHero.cpp
    sed '/^#include/d' Source/Posadka35/PosadkaReunion.cpp
    echo '#include "Checks.inl"'
} > "$out/Adapter.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -ITests/ReunionAdapter -ISource/Posadka35 "$out/Adapter.cpp" -o "$out/check"
"$out/check"
