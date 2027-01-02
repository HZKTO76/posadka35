#!/usr/bin/env bash
# From unreal/. Exercise parking with actual steering, driving and player call sites.
set -euo pipefail
out=${1:?Usage: bash Tests/WalkSteer/run.sh output-directory}
src=Source/Posadka35
base=Tests/WalkSteer
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--Os -s}"
{
    echo '#include "Mimic.h"'
    sed -n '/^    void SetParked(/p; /^    double ParkedSteer(/p' "$src/PosadkaCar.h"
    echo '};'
    sed -n '/^void APosadkaCar::SetParked(/,/^}/p' "$src/PosadkaCar.cpp"
    # Extract just the parking transitions. WalkerPair covers possession and collision.
    calls=$(sed -n '/^APosadkaWalker\* APosadkaWalker::Leave(/,/^}/p' "$src/PosadkaWalker.cpp" | grep 'Car->SetParked(')
    echo 'void Leave(APosadkaCar* Car,bool Rollback) {'
    echo "$calls" | sed -n '1p'
    echo '    if (Rollback) {'
    echo "$calls" | sed -n '2p'
    echo '    }'
    echo '}'
    echo 'void Return(APosadkaCar* Car,bool bForce) {'
    sed -n '/^bool APosadkaWalker::Return(/,/^}/p' "$src/PosadkaWalker.cpp" | grep 'Car->SetParked('
    echo '}'
    echo '#include "Check.inl"'
} | "${CXX:-c++}" -x c++ -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -pipe "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" - -o "$out/walk-steer"
"$out/walk-steer"
