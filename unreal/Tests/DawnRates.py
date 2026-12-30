"""№28. Сверить исходы C++ на трёх частотах при разной квантизации ввода."""
import csv
from pathlib import Path
import sys


def compare(folder, name, keys, expected):
    cases = {}
    with (folder / ('dawn-' + name + '.csv')).open(encoding='utf-8', newline='') as file:
        for row in csv.DictReader(file):
            rate = int(row.pop('hz'))
            path = tuple(row.pop(k) for k in keys)
            if name == 'world':
                assert int(row.pop('frames')) == rate * 24
            elif name == 'runs':
                taps = tuple(int(row.pop(k)) for k in ('first_frame', 'second_frame'))
                # Полуоткрытые интервалы. Расчёт в целых тактах без допуска контроллера.
                hit_a = 45 * rate <= 100 * taps[0] < 95 * rate
                hit_b = 120 * rate <= 100 * taps[1] < 170 * rate
                assert int(row['notes']) == int(hit_a) + int(hit_a and hit_b)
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
    n = compare(root, 'runs', ('route', 'attempt'), 36)
    m = compare(root, 'world', ('route', 'duet'), 8)
    k = compare(root, 'directions', ('route', 'width', 'height'), 12)
    print(f'DawnRates: {n} inputs, {m} takes, {k} maps agree at 30/60/120 Hz')
