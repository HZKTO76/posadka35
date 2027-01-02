#!/usr/bin/env bash
# From unreal/ after Tests/Carry.sh. Both paths may contain spaces.
set -euo pipefail
if [[ ( $# != 2 && $# != 3 ) || -z $1 || -z $2 ]]; then
    echo "Usage: bash Tests/CarryStage/run.sh <Carry.sh results> <stage output directory> [Content directory with PosadkaStory/Voices]" >&2
    exit 2
fi
data=$1
out=$2
base=$(dirname "$0")
src=Source/Posadka35
for input in "$data/Data/runtime/"{hero.gait,utug.rig,kasper_carry.pose,kasper_seated.pose} \
             "$data/Game/runtime/kasper_melange.rig" Content/PosadkaData/runtime/hero.rig; do
    [[ -s "$input" ]] || { echo "Missing input: $input" >&2; exit 2; }
done
mkdir -p "$out"
# Supply the simulated engine interfaces before the original method bodies.
{
    echo '#include "Mimic.h"'
    echo '#include "PosadkaMountedVoices.h"'
    for file in "$src"/{PosadkaRigStreams.h,PosadkaKros.h,PosadkaKros.cpp,PosadkaMountedStory.h,PosadkaMountedStory.cpp}; do
        printf '// %s\n' "$file"
        sed -E '/^#(include|pragma)/s/.*//' "$file"
    done
    # Use the original flow from the shop decision up to the next driving
    # shot. Lighting and the other, in-car, camera are outside this test.
    echo '#include "Route.inl"'
    sed -n '/^void APosadkaMode::EndStoryShot()/,/^    if (Weather.Read()/ { /^    if (Weather.Read()/!p; }' "$src/PosadkaStory.cpp"
    echo '    return true; }'
    sed -n '/^bool APosadkaMode::TickStory(/,/^    if (!StoryCamera)/ { /^    if (!StoryCamera)/!p; }' "$src/PosadkaStory.cpp"
    echo '    return true; }'
    echo '#include "Check.inl"'
} > "$out/Stage.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" "$out/Stage.cpp" -o "$out/stage"
"$out/stage" "$data" "${@:3}" | tee "$out/stage.csv"
