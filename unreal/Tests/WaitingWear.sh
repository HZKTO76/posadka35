#!/usr/bin/env bash
# From unreal/. Rebuild the same six P35W packets as WardrobeBake using
# the supplied P35H actors. Put all outputs outside the source data trees.
set -euo pipefail
out=${1:?Usage: bash Tests/WaitingWear.sh output [DATA [UTUGDATA]]}
data=${2:-Content/PosadkaData}
partner=${3:-"$data"}
mkdir -p "$out"
python3 -B - "$data" "$partner" "$out" <<'PY'
from pathlib import Path
import sys
sys.path.insert(0, 'Content/Python/Wardrobe')
import WardrobeBake as w
hero, partner, out = map(Path, sys.argv[1:])
for role in w.STYLES:
    for slot in range(1,4):
        w.bake(hero if role == 'hero' else partner, role, slot, out/role/str(slot))
PY
read -ra opts <<< "${FLAGS:--O3}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" \
    Tests/WaitingWear.cpp -o "$out/WaitingWear"
"$out/WaitingWear" "$data" "$partner" "$out" > "$out/cuffs.csv"
