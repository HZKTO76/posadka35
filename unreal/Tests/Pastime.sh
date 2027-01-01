#!/usr/bin/env bash
# From unreal/. Same generated P35H data as Tests/Reunion.sh.
set -euo pipefail
out=${1:?Usage: bash Tests/Pastime.sh results [PosadkaData [UtugData]]}
data=${2:-Content/PosadkaData}
partner=${3:-"$data"}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for t in Pastime StreetReferences WaitingPose SwitchWindow ReunionLines ReunionLook; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$t.cpp" -o "$out/$t"
done
"$out/StreetReferences" > "$out/street-references.csv"
"$out/SwitchWindow" > "$out/window.csv"
"$out/ReunionLines" > "$out/lines.csv"
python3 -B - "$data/runtime/world.json" <<'PY' | "$out/Pastime" > "$out/timelines.csv"
import json
import sys
with open(sys.argv[1],encoding="utf-8") as f:
    for item in json.load(f)["poi"]:
        if item["id"] in ("дк","продукты","гараж","вокзал","привокзал","мост","площадь"):
            print(item["id"],*item["position"][:2])
PY
"$out/WaitingPose" "$data" "$partner" > "$out/gestures.csv"
"$out/ReunionLook" "$data" "$partner" > "$out/look.csv"
bash Tests/Reunion.sh "$out/reunion" "$data" "$partner"
