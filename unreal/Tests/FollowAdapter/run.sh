#!/usr/bin/env bash
# Run from unreal/. Replace UE geometry and movement services, not game logic.
set -euo pipefail
out=${1:?Usage: bash Tests/FollowAdapter/run.sh output-directory}
src=Source/Posadka35
base=Tests/FollowAdapter
mkdir -p "$out"
{
    # Share basic math, possession, box owner and avatar stubs with WalkerPair.
    sed '/^struct FVector$/,$d; /^#pragma once/d' Tests/WalkerPair/Mimic.h
    echo '#include "Geometry.h"'
    sed -n '/^struct APlayerController;$/,/^struct Movement$/{ /^struct Movement$/!p; }' Tests/WalkerPair/Mimic.h
    echo '#include "Motion.h"'
    sed -E '/^#|^    APosadkaWalker\(\);|^    virtual void /d
        s/^(private|protected):/public:/' "$src/PosadkaWalker.h"
    echo 'namespace PosadkaWalk {'
    sed -n '/^constexpr float Radius /p; /^constexpr float HalfHeight /p;
        /^static bool WithinReach(/,/^}/p' "$src/PosadkaWalker.cpp"
    echo '}'
    sed -En '/^bool APosadkaWalker::(HasHero|HoldsCar|ToggleView|Supported|CanHandOver|HandOver|ReadyToBoard|CanReturn)\(/,/^}/p' "$src/PosadkaWalker.cpp"
    sed -n '/^void APosadkaWalker::GuideCompanion(/,/^}/p' "$src/PosadkaFollow.cpp"
    echo '#include "Check.inl"'
} > "$out/Guide.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" "$out/Guide.cpp" -o "$out/guide"
"$out/guide"
