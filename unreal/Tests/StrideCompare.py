"""Одинаковые маршруты с 9d7d1a6. Из unreal/ в составе Tests/Locomotion.sh."""
from pathlib import Path
import sys

from PivotCompare import SAMPLES
from Reversal import ROOT, keys, load


def compare(out):
    fields = ('sole_cm_s', 'peak_cm_s', 'knee_m_s', 'boot_m_s', 'boot_delta_v_m_s')
    jobs = (
        ('HaltPass/turns.csv', 'PivotPaths.csv', SAMPLES),
        ('PivotContact/ExtraAfter.csv', 'PivotExtra.csv', keys((30, 60, 75, 110, 150), 1)),
        ('Reversal/After.csv', 'Reversal.csv', keys((105, 120, 130, 140, 150, 165, 175), 0)),
    )
    total = contacts = frames = 0
    better = dict.fromkeys(fields, 0)
    for ref, name, cases in jobs:
        old, new = load(ROOT/ref, cases), load(out/name, cases)
        for key, row in new.items():
            total += 1
            contacts += int(row['contacts'])
            frames += int(row['frames'])
            assert row['contacts'] >= old[key]['contacts'], (key, 'contacts')
            for field in fields:
                delta = row[field] - old[key][field]
                assert delta <= .010001, (key, field, delta)
                better[field] += delta < -.01
            # Отдельно удерживаем оба худших изменения из сравнения с ранней опорой.
            if key == (0, 30, -45, 0):
                assert row['knee_m_s'] < .90*old[key]['knee_m_s']
            if key == (1, 120, -90, 1):
                assert row['boot_delta_v_m_s'] < .80*old[key]['boot_delta_v_m_s']
    assert better['knee_m_s'] >= 100 and better['boot_delta_v_m_s'] >= 40
    print(f'Stride: {4*total} paths, {frames} frames, {contacts} contacts, '
          f'lower by more than .01 in groups of {total}: {better}')


if __name__ == '__main__':
    compare(Path(sys.argv[1]))
