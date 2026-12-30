#!/usr/bin/env bash
# From unreal/. Each run uses a fresh temporary directory for the mock Saved/.
set -euo pipefail
out=${1:?Usage: bash Tests/DuoSave/run.sh output-directory}
base=Tests/DuoSave
src=Source/Posadka35
mkdir -p "$out"
{
    echo '#include "Mimic.h"'
    sed -En '/^(bool WriteProfile|FString StoryPath|bool StorySaveEnabled|bool ReadStoryPair|bool APosadkaMode::(ReadStory|SaveStory))\(/,/^}/p' "$src/PosadkaSave.cpp"
    sed -En '/^void APosadkaMode::(RestoreLead|RecordLead)\(/,/^}/p' "$src/PosadkaDuo.cpp"
    echo '#include "Check.inl"'
} > "$out/Slots.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" "$out/Slots.cpp" -o "$out/slots"
"$out/slots" "$(mktemp -d "$out/session.XXXXXXXX")"
