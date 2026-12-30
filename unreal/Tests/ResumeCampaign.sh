#!/usr/bin/env bash
# Run from unreal/. The existing CarryStage game-mode adapter replaces UE services.
set -euo pipefail
out=${1:?Usage: bash Tests/ResumeCampaign.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
{
    echo '#include "Mimic.h"'
    for file in "$src"/{PosadkaRigStreams.h,PosadkaKros.h,PosadkaKros.cpp}; do
        sed -E '/^#(include|pragma)/s/.*//' "$file"
    done
    # The original mock lacks the paint shop. Supply its distance in metres.
    sed -e '/case Stop::Square: return square;/a\        case Stop::Paint: return 10.;' \
        -e '/^static void testProjector()/,$d' Tests/CarryStage/Route.inl
    sed -n '/^void APosadkaMode::EndStoryShot()/,/^    if (Weather.Read()/ { /^    if (Weather.Read()/!p; }' "$src/PosadkaStory.cpp"
    echo '    return true; }'
    sed -n '/^bool APosadkaMode::TickStory(/,/^    if (!StoryCamera)/ { /^    if (!StoryCamera)/!p; }' "$src/PosadkaStory.cpp"
    echo '    return true; }'
    echo '#include "ResumeCampaign.cpp"'
} > "$out/ResumeAdapter.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -ITests -ITests/CarryStage -I"$src" "$out/ResumeAdapter.cpp" -o "$out/resume"
"$out/resume" | tee "$out/checkpoints.csv"
