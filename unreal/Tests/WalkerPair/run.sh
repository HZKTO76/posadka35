#!/usr/bin/env bash
# Run from unreal/. No game assets, UE SDK or saved profiles are used.
set -euo pipefail
out=${1:?Usage: bash Tests/WalkerPair/run.sh output-directory}
src=Source/Posadka35
base=Tests/WalkerPair
mkdir -p "$out"
{
    echo '#include "Mimic.h"'
    # Expose fields only for the fixture. Avoid instantiating UE components.
    sed -E '/^#|^    APosadkaWalker\(\);|^    virtual void (BeginPlay|Tick)\(/d
        /^    bool CanHandOver/i\    template<class T> T* FindComponentByClass() const {return Hero;}
        s/^(private|protected):/public:/' "$src/PosadkaWalker.h"
    echo 'namespace PosadkaWalk {'
    sed -n '/^constexpr float Radius /p; /^constexpr float HalfHeight /p;
        /^static bool FindExit(/,/^}/p; /^static float CameraFraction(/,/^}/p; /^static bool WithinReach(/,/^}/p' "$src/PosadkaWalker.cpp"
    echo '}'
    sed -En '/^bool APosadkaWalker::PlanExit\(/,/^}/p
        /^bool APosadkaWalker::(HasHero|HoldsCar|ToggleView|Supported|CanHandOver|HandOver|ReadyToBoard|CanReturn|Return)\(/,/^}/p
        /^void APosadkaWalker::CalcCamera\(/,/^}/p
        /^void APosadkaWalker::EndPlay\(/,/^}/p' "$src/PosadkaWalker.cpp"
    sed -En '/^void APosadkaMode::TickBoarding\(/,/^}/p' "$src/PosadkaMode.cpp"
    sed -En '/^bool APosadkaMode::(FixedDoor|CanBoard|TryReturn)\(/,/^}/p' "$src/PosadkaMode.cpp"
    sed '/^#include/d' "$src/PosadkaDoorSwing.cpp" "$src/PosadkaDitchMode.cpp"
    sed '/^#include/d' "$src/PosadkaDuo.cpp"
    sed -En '/^void APosadkaMode::TickProof\(/,/^}/p' "$src/PosadkaProof.cpp"
    echo '#include "Check.inl"'
} > "$out/Pair.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" "$out/Pair.cpp" -o "$out/pair"
"$out/pair"
