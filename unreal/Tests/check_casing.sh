#!/usr/bin/env bash
# Из unreal после RestoreData. Для сравнения нужна история до 05ffde2.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/CasingCheck.XXXXXX)
echo "$q"
flags=(-std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
build() { "${CXX:-g++}" "${flags[@]}" "$@"; }
build Tests/CasingImpact.cpp -o "$q/CasingImpact"
"$q/CasingImpact" > "$q/after.csv"
if [[ ${1:-} == --baseline ]]; then
    base=05ffde2d0803c5d72149621ddcb0a71387e56bc9
    mkdir "$q/old"
    git archive "$base" Source/Posadka35 Tests/{BeadRig.h,StreetKerb.h,TyreCurb.cpp} Source/PosadkaBake/Private/P35Mesh.h | tar -x -C "$q/old"
    cp Tests/CasingImpact.cpp "$q/old/Tests/"
    build "$q/old/Tests/CasingImpact.cpp" -o "$q/old/CasingImpact"
    "$q/old/CasingImpact" --report > "$q/before.csv"
    python3 - "$q" <<'PY'
from pathlib import Path
import csv, sys

old,new=[list(csv.DictReader((Path(sys.argv[1])/f'{s}.csv').open())) for s in ('before','after')]
assert len(old)==len(new)==6912
for a,b in zip(old,new):
    for key in ('id','corner','direction','fps','initial_air','sequence','tear','loss','air_1',
                'empty_tick','final_radius_mm','final_drop_mm'):
        assert a[key]==b[key],(key,a,b)
    assert b['pass']=='1'
    assert all(float(b[k])==0 for k in ('jump_mm','jump_drop_mm','repeat_mm','repeat_drop_mm'))
for k in ('jump_mm','repeat_mm','peak_step_mm'):
    before,after=(max(float(row[k]) for row in rows) for rows in (old,new))
    print(k, before, '->', after)
    assert before>after
print('longest settling time to 0.01 mm in ticks',max(int(r['settled_tick']) for r in new))
PY
    for src in . "$q/old"; do
        dir="$q"
        if [[ "$src" != . ]];then dir="$src"; fi
        build "$src/Tests/TyreCurb.cpp" -o "$dir/TyreCurb"
        "$dir/TyreCurb" --rim > "$dir/rim.csv"
    done
    cmp "$q/rim.csv" "$q/old/rim.csv"
fi
echo "Casing OK   $q"
