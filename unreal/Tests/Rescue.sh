#!/usr/bin/env bash
# From unreal/ after PrepareCarry.ps1 or KasperBake.py --carry.
set -euo pipefail
rig=${1:?Usage: bash Tests/Rescue.sh kasper_melange.rig output}
out=${2:?Expected output directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for test in Handoff StoryReply SideJob SoundDesk RescueSignal RescueContact RescueFace KasperTongue RescueFrame; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
    case "$test" in
        RescueFrame) continue;;
        RescueSignal|RescueContact|RescueFace|KasperTongue) args=("$rig");;
        *) args=();;
    esac
    "$out/$test" "${args[@]}" > "$out/$test.csv"
    echo "$test OK"
done
bash Tests/ResumeCampaign.sh "$out/resume"
