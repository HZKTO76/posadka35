#!/usr/bin/env bash
# From unreal/. No profile or Unreal Engine required.
set -euo pipefail
out=${1:?Usage: bash Tests/SecondPass.sh results}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for t in StoryProof StoryRetake StoryReply Story StoryLines StoryCue StoryBrake Handoff; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG "Tests/$t.cpp" -o "$out/$t"
    "$out/$t" > "$out/$t.csv"
done
"$out/StoryProof" --csv > "$out/steps.csv"
"$out/StoryRetake" --brake > "$out/second.csv"
for suite in WalkerPair DuoSave ReunionAdapter; do
    bash "Tests/$suite/run.sh" "$out/$suite"
done
cat "$out"/{Story,StoryLines,StoryProof,StoryRetake}.csv
