#!/usr/bin/env bash
# Из unreal/. Сравнение с исходным кодом №91 до правки удара и инерции.
set -euo pipefail
data=${1:?Content/PosadkaData}
out=${2:?Saved/ShotMotion}
utug=${3:-$data}
src=Source/Posadka35
base=f8780ddb518ba949c753b44355f18792013366e4
mkdir -p "$out/old"
for file in PosadkaDesk{Stage,Pose,Props,Run,Scene}.h; do
    git show "$base:unreal/$src/$file" > "$out/old/$file"
done
read -ra flags <<< "${FLAGS:--O2}"
for version in before after; do
    cc=("${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
    if [[ "$version" == before ]]; then cc+=(-DP35_PRE_STRIKE -I"$out/old"); fi
    "${cc[@]}" -I"$src" Tests/DeskStrike.cpp -o "$out/$version"
    "$out/$version" "$data" "$utug" > "$out/$version.csv"
    "$out/$version" "$data" "$utug" --switch > "$out/$version-cut.csv"
    "${cc[@]}" -I"$src" Tests/DeskSheet.cpp -o "$out/sheet-$version"
    "$out/sheet-$version" > "$out/sheet-$version.csv"
done
python3 -B - "$out" <<'PYTHON'
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])
def rows(name):
    with (root / (name+'.csv')).open() as f:
        return list(csv.DictReader(f))

before, after = rows('before'), rows('after')
assert len(before) == len(after) == 1491
for a, b in zip(before, after):
    for key in ('hz', 'second', 'tick', 'state', 'matched', 'key_cue'):
        assert a[key] == b[key]
for hz in (30, 60, 120):
    frames = [r for r in after if int(r['hz']) == hz]
    contacts = [r for r in frames if int(r['contact_cue'])]
    assert len(contacts) == 13
    for row in contacts:
        if row['contact_cue'] == '2':
            assert int(row['tick']) == hz // 10
        elif row['contact_cue'] == '3':
            assert int(row['tick']) == int(row['second']) + hz // 10
    peak = max(float(r['hand_step_cm']) for r in frames)
    assert peak < 100 / hz
    print(f'{hz} Hz, {len(contacts)} contacts, max step {peak:.5f} cm')

old, new = rows('sheet-before'), rows('sheet-after')
assert len(old) == len(new) == 72
for a, b in zip(old, new):
    for key in ('hz', 'release_tick', 'resume_tick', 'exit_tick'):
        assert a[key] == b[key]
    assert float(b['peak_delta_cm_s']) <= float(a['peak_delta_cm_s']) + .001
print('DeskSheet 72 releases, exit tick unchanged')
PYTHON
if [[ ${CLIP:-0} == 1 ]]; then
    PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}" "${BPY:-python3}" -B \
        Tests/DeskStrikeView.py "$out/before" "$out/after" "$data" "$utug" "$out/DeskStrike.mp4" --stills
fi
