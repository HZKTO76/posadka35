#!/usr/bin/env bash
# Из unreal. Передайте каталог wheels из Tests/check_brake_fit.sh для проверки P35M.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/DentedSupport.XXXXXX)
echo "$q"
flags=(-std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
"${CXX:-g++}" "${flags[@]}" Tests/DentedSupport.cpp -o "$q/Support"
"$q/Support" > "$q/dense.csv"
"$q/Support" --cost > "$q/cost.csv"
python3 - "$q" <<'PY'
import csv,sys
from pathlib import Path
q=Path(sys.argv[1])
profiles=list(csv.DictReader((q/'dense.csv').open()))
assert len(profiles)==384
for case in range(4):
    rows=[r for r in profiles if int(r['case'])==case]
    print('trial',case,'poses',sum(int(r['phases']) for r in rows),'moved',sum(int(r['lowered']) for r in rows),
          'before',max(float(r['old_gap_mm']) for r in rows),'after',
          min(float(r['min_gap_mm']) for r in rows),max(float(r['max_gap_mm']) for r in rows),'mm')
PY
if [[ $# -gt 0 ]]; then
    "${CXX:-g++}" "${flags[@]}" Tests/RollingMesh.cpp -o "$q/Mesh"
    "$q/Mesh" "$1" > "$q/mesh.csv"
fi
echo "DentedSupport OK   $q"
