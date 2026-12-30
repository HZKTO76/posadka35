"""№29. Сверить исходы C++ на трёх частотах при разной квантизации ввода."""
import csv
from pathlib import Path
import sys


def compare(folder, name, keys, expected):
    cases = {}
    with (folder / ('steps-' + name + '.csv')).open(encoding='utf-8', newline='') as file:
        for row in csv.DictReader(file):
            rate = int(row.pop('hz'))
            path = tuple(row.pop(k) for k in keys)
            if name == 'world':
                assert int(row.pop('frames')) == rate * 31
                peak = float(row.pop('peak_cm_s'))
                assert 63.9 < peak <= 64.0 and int(row['hits']) == 6
            elif name == 'runs':
                together = (int(row['hits']) >= 4 or int(row['help']) >= 3) and path[2] != '2'
                assert int(row['together']) == int(row['solo30']) == together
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
    n = compare(root, 'runs', ('echo', 'hurt', 'mix', 'style'), 100)
    m = compare(root, 'world', ('foot', 'mix'), 6)
    print(f'StepsRates: {n} inputs, {m} takes agree at 30/60/120 Hz')
