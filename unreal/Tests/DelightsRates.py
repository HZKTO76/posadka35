"""№30. Сверка одного и того же ввода в контроллере и в мире."""
import csv
from pathlib import Path
import sys


def compare(folder, name, keys, expected):
    cases = {}
    with (folder / ('delights-' + name + '.csv')).open(encoding='utf-8', newline='') as file:
        for row in csv.DictReader(file):
            rate = int(row.pop('hz'))
            path = tuple(row.pop(k) for k in keys)
            if name == 'world':
                assert int(row.pop('frames')) == rate * 27
                assert int(row.pop('held_frames')) == 1 + rate * 33 // 10
                assert int(row['hits']) == 63 and row['choice'] == path[1]
                assert row['stops'] == '1' and row['cuts'] == '13'
            else:
                mix, _, style, pick = map(int, path)
                won = style in (0, 1, 5, 8)
                assert int(row['won']) == won and int(row['solo']) == (won and mix != 2)
                assert int(row['ticket']) == (won and pick != 2)
                assert int(row['bytes']) <= 128
            values = cases.setdefault(path, {})
            assert rate not in values
            values[rate] = row
    assert len(cases) == expected
    for path, values in cases.items():
        assert set(values) == {30, 60, 120}
        assert values[30] == values[60] == values[120], (path, values)
    return len(cases)


if __name__ == '__main__':
    root = Path(sys.argv[1])
    n = compare(root, 'runs', ('mix', 'foot', 'style', 'pick'), 156)
    m = compare(root, 'world', ('foot', 'mix'), 6)
    print(f'DelightsRates: {n} inputs, {m} takes agree at 30/60/120 Hz')
