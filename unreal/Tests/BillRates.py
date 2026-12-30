"""№27. Отличить разброс времени ввода от ошибки интегратора."""
from collections import defaultdict
import csv
from pathlib import Path
import sys


def trials(path):
    groups = defaultdict(list)
    with path.open(encoding='utf-8', newline='') as stream:
        for row in csv.DictReader(stream):
            groups[int(row.pop('hz'))].append(row)
    assert sorted(groups) == [30, 60, 120]
    assert groups[30]
    return zip(groups[30], groups[60], groups[120], strict=True)


def spread(values):
    return max(values) - min(values)


def verify(folder):
    runs, last, worst = 0, 0, 0.
    for rows in trials(folder/'bill-runs.csv'):
        offsets = [int(row.pop('frame')) / hz for row, hz in zip(rows, (30, 60, 120))]
        stop = [float(row.pop('stop_cm')) for row in rows]
        assert rows[0] == rows[1] == rows[2], rows
        runs += 1
        if rows[0]['attempt'] == 'last':
            # Одним кадром раньше границы — три разных момента в секундах.
            compensated = [y - 128*t for y, t in zip(stop, offsets)]
            assert spread(compensated) < .002 and spread(stop) <= 3.201
            worst = max(worst, spread(stop))
            last += 1
        else:
            assert spread(stop) == 0.
    world, dt, dx = 0, 0., 0.
    for rows in trials(folder/'bill-world.csv'):
        # Здесь управление отпускают на первом кадре после пересечения порога.
        seconds = [int(row.pop('frames')) / hz for row, hz in zip(rows, (30, 60, 120))]
        lateral = [float(row.pop('x')) for row in rows]
        assert rows[0] == rows[1] == rows[2], rows
        dt = max(dt, spread(seconds))
        dx = max(dx, spread(lateral))
        world += 1
    assert dt <= .11 and dx <= 2.301 and world == 8 and last > 0
    print(f'BillRates: {runs} cases, {last} last frames, max {worst:.3f} cm. '
          f'{world} stage cases, {dt:.4f} s, {dx:.3f} cm')


if __name__ == '__main__':
    verify(Path(sys.argv[1]))
