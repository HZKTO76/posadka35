#!/usr/bin/env bash
# Из unreal после RestoreData. Опционально передать каталог проверенных колёс из check_brake_fit.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/RimPlane.XXXXXX)
echo "$q"
flags=(-std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
"${CXX:-g++}" "${flags[@]}" Tests/MetalGround.cpp -o "$q/Ground"
"$q/Ground" Content/PosadkaData "$@" > "$q/profile.csv"
"$q/Ground" Content/PosadkaData --moving "$@" > "$q/moving.csv"
python3 - "$q" <<'PY'
import csv,sys
from pathlib import Path
for name in ('profile','moving'):
    rows=list(csv.DictReader((Path(sys.argv[1])/f'{name}.csv').open()))
    supported=[r for r in rows if r['supported']==r['prior_supported']=='1']
    assert len(rows)==46656 and len({(r['id'],r['corner']) for r in supported})==96
    counts=[sum(float(row[col])<-.001 for row in supported) for col in ('before_mm','after_mm')]
    assert counts[0]>0 and counts[1]==0
    print(name, 'both in travel', len(supported), 'below plane', *counts)
PY
echo "RimPlane OK   $q"
