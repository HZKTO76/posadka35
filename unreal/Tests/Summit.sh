#!/usr/bin/env bash
# Из unreal/. Тесты сцен выполняются без UE, использованы настоящие данные героев.
set -euo pipefail
out=${1:?bash Tests/Summit.sh Saved/Summit [PosadkaData] [UtugData]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out/scene"
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for part in Deck Walk Sound Lines Export; do
    dir=$out
    if [[ "$part" == Export ]]; then dir="$out/scene"; fi
    "${CXX:-c++}" "${flags[@]}" "Tests/Summit$part.cpp" -o "$dir/Summit$part"
done
"$out/SummitDeck" > "$out/summit-deck.csv"
"$out/SummitWalk" "$data" "$utug" > "$out/summit-walk.csv"
"$out/SummitSound" > "$out/summit-sound.csv"
"$out/SummitLines" > "$out/summit-lines.csv"
for part in Pose Scene Sound Signal; do
    "${CXX:-c++}" "${flags[@]}" "Tests/Disc$part.cpp" -o "$out/Disc$part"
done
"$out/DiscSignal" > "$out/disc-signal.csv"
"$out/DiscScene" > "$out/disc-scene.csv"
"$out/DiscPose" "$data" "$utug" > "$out/disc-pose.csv"
"$out/DiscSound" > "$out/disc-sound.csv"
for plan in 1 2 3 4; do
    "$out/scene/SummitExport" "$data" "$utug" "$out/scene" "$plan" "-$plan" > "$out/plan$plan.csv"
done
python3 - "$out" <<'PY'
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])
with (root / 'timing.csv').open('w', newline='') as out:
    writer = csv.writer(out, lineterminator='\n')
    for plan in (1, 2, 3, 4):
        with (root / f'plan{plan}.csv').open() as csv_file:
            rows = csv.reader(csv_file)
            header = next(rows)
            if plan == 1:
                writer.writerow(['plan'] + header)
            last = None
            for row in rows:
                state = (row[1], row[3], *row[6:])
                if last != state or int(row[0]) % 24 == 0:
                    writer.writerow([plan] + row)
                last = state
PY
bash Tests/DawnDirections.sh "$out" Summit
bash Tests/StarletWorld.sh "$out" --summit
