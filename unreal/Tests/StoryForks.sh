#!/usr/bin/env bash
# From unreal/ with restored project data. Keep the generated fixtures outside Source.
set -euo pipefail
data=${1:?Usage: bash Tests/StoryForks.sh DATA OUT}
out=${2:?Output directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for t in StoryForks StationStakeout SideJob Story StoryLines StoryReply Handoff EndingPaths ReceiptLines Reunion ReunionLines SwitchWindow Expression SpokenClues; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG "Tests/$t.cpp" -o "$out/$t"
    args=()
    if [[ $t == StationStakeout ]]; then args=("$data/runtime/traffic.bin"); fi
    "$out/$t" "${args[@]}" > "$out/$t.csv"
    echo "$t OK"
done
bash Tests/ReunionAdapter/run.sh "$out/reunion"
bash Tests/StationAdapter/run.sh "$out/plate"
bash Tests/ResumeCampaign.sh "$out/resume"
python3 -B Tests/ProjectorHud.py --check
