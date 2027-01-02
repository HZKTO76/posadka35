"""Резкие развороты на шаге. Запуск из unreal/ в составе Tests/Locomotion.sh."""
import csv
from itertools import product
from math import isfinite
from pathlib import Path
import sys

from PivotCompare import SAMPLES

ROOT = Path('Docs/Handoff')


def keys(angles, ramp):
    return set(product((0, 1), (30, 60, 120), (*angles, *(-a for a in angles)), [ramp]))


def load(path, expected):
    rows = {}
    with path.open(newline='') as stream:
        for row in csv.DictReader(stream):
            key = tuple(int(row[n]) for n in ('utug', 'hz', 'angle_deg', 'ramp'))
            assert key not in rows and key in expected, (path, key)
            values = {k: float(v) for k, v in row.items()}
            assert all(map(isfinite, values.values()))
            assert values['paths'] == 4 and values['frames'] == 4*key[1]
            assert values['contacts'] >= 2*key[1]
            rows[key] = values
    assert rows.keys() == expected
    return rows


def check(base, run, expected):
    old, new = load(ROOT/base, expected), load(run, expected)
    for k, row in new.items():
        assert row['contacts'] >= old[k]['contacts'], (k, 'contacts')
        for field in ('peak_cm_s', 'sole_cm_s', 'boot_m_s', 'knee_m_s', 'boot_delta_v_m_s'):
            assert row[field] <= old[k][field]+.01, (k, field)
        if not k[3] and abs(k[2]) in (135, 180) and k[1] == 120:
            assert row['peak_cm_s'] < .90*old[k]['peak_cm_s'], k
    improved = sum(row['peak_cm_s'] < old[k]['peak_cm_s']-.01 for k, row in new.items())
    print(f'{run.name}: {improved}/{len(new)} lower peaks, {sum(int(r["contacts"]) for r in new.values())} contacts')
    return improved


if __name__ == '__main__':
    out = Path(sys.argv[1])
    check('PivotContact/After.csv', out/'PivotPaths.csv', SAMPLES)
    check('PivotContact/ExtraAfter.csv', out/'PivotExtra.csv', keys((30, 60, 75, 110, 150), 1))
    count = check('Reversal/Before.csv', out/'Reversal.csv', keys((105, 120, 130, 140, 150, 165, 175), 0))
    assert count >= 20
