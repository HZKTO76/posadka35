"""№31. Решения и фактическое время допустимого ввода на трёх частотах."""
import csv
import sys
from pathlib import Path


def check(folder, name, keys, expected):
    cases = {}
    with (folder / ('fair-' + name + '.csv')).open(encoding='utf-8', newline='') as file:
        for row in csv.DictReader(file):
            hz = int(row.pop('hz'))
            key = tuple(int(row.pop(k)) for k in keys)
            pilot, route = key[:2]
            if name == 'runs':
                cue = (1620 if pilot == 1 else 1250) + (230 if route > 2 else 0)
                tap = int(row.pop('tap_frame'))
                assert (cue - 250)*hz <= tap*1000 < (cue + 250)*hz
                assert int(row['driver_at_end']) == (3 - pilot if key[2] == 6 else pilot)
                assert int(row['key']) == (route % 2 and key[2] in (0, 4, 6))
                assert int(row['bytes']) <= 128
            elif name == 'world':
                assert 5 < int(row.pop('frames')) / hz < 8
                assert int(row['bag_visible']) == (route == 1)
            else:
                assert int(row.pop('lit_frames')) * 2 == hz
            by_rate = cases.setdefault(key, {})
            assert hz not in by_rate
            by_rate[hz] = row
    assert len(cases) == expected
    for k, by_rate in cases.items():
        assert set(by_rate) == {30, 60, 120}
        assert by_rate[30] == by_rate[60] == by_rate[120], (k, by_rate)
    return len(cases)


if __name__ == '__main__':
    root = Path(sys.argv[1])
    n = check(root, 'runs', ('pilot', 'route', 'style'), 56)
    w = check(root, 'world', ('pilot', 'route'), 8)
    m = check(root, 'directions', ('driver', 'route', 'width', 'height'), 24)
    print(f'FairRates: {n} journeys, {w} takes, {m} maps agree at 30/60/120 Hz')
