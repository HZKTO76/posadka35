#!/usr/bin/env bash
# From unreal/ with Git history, C++20 and Python. No UE, Chaos or external assets.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
d=$(mktemp -d "$PWD/Saved/Landing.XXXXXX")
echo "$d"
mkdir "$d/base"
git -C .. archive 8f667b7:unreal Source Tests/ReleaseActor.py Tests/ReleaseActor.inl \
    Tests/BeadRig.h Tests/TyreOnset.py Tests/TyreOnset.inl Tests/PlaneProbe.inl | tar -xf - -C "$d/base"
cp Tests/LandingActor.py Tests/LandingActor.inl Tests/TyreLanding.cpp "$d/base/Tests/"
for version in before after; do
    root=$PWD
    opts=()
    if [[ $version == before ]]; then root=$d/base; opts=(--report); fi
    (
        cd "$root"
        "${CXX:-g++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -O2 Tests/TyreLanding.cpp -o "$d/$version"
        status=0
        "$d/$version" > "$d/$version.csv" || status=$?
        if [[ $version == before ]]; then test "$status" -eq 1; else test "$status" -eq 0; fi
        python3 -B Tests/LandingActor.py "${opts[@]}" --wheel "$d/$version-pose.csv" > "$d/$version-step.csv"
    )
done

python3 - "$d" <<'PY'
import collections
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])
def read(name):
    with (root/name).open() as f:
        return list(csv.DictReader(f))

with (root/'summary.csv').open('w', newline='') as out:
    table = csv.writer(out, lineterminator='\n')
    table.writerow(['version','trial','runs','first_mismatch','no_failure','front','all','wrong_steps'])
    for version in ['before','after']:
        rows = read(version+'.csv')
        count = sum(r['pass'] == '0' for r in rows)
        if len(rows) != 9216 or count != (4548 if version == 'before' else 0):
            raise ValueError(('unexpected bench result', version, count))
        replay = read(version+'-step.csv')
        first = [r for r in replay if r['tick'] == r['first']]
        bad = sum(r['mask'] != r['expected'] for r in first)
        if len(first) != 864 or bad != (360 if version == 'before' else 0):
            raise ValueError(('unexpected first contacts', version, bad))
        for trial in sorted({r['trial'] for r in first}):
            rows = [r for r in first if r['trial'] == trial]
            masks = collections.Counter(int(r['mask']) for r in rows)
            if len(rows) != 144 or masks.keys() - {0, 3, 15}:
                raise ValueError(('incomplete landing series', version, trial))
            table.writerow([version,trial,len(rows),sum(r['mask'] != r['expected'] for r in rows),
                            masks[0],masks[3],masks[15],
                            sum(r['mask'] != r['expected'] for r in replay if r['trial'] == trial)])
PY
cat "$d/summary.csv"
