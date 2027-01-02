"""Проверки прерываний. Сравниваются одни и те же моменты двух стендов FaceStage."""
import csv
import math
from collections import defaultdict
from pathlib import Path
import sys


def read(path):
    runs = defaultdict(list)
    with path.open(newline='') as stream:
        for row in csv.reader(stream):
            assert len(row) == 16
            key = tuple(row[:7])
            assert int(row[7]) == len(runs[key])
            data = tuple(map(float, row[8:]))
            assert all(map(math.isfinite, data))
            runs[key].append(data)
    assert len(runs) == 117
    for key, series in runs.items():
        assert len(series) == 2 + int(key[-1])*2//5
        assert not any(series[-1][2:])
    return runs


def step(series):
    return max(abs(a-b) for prev, curr in zip(series, series[1:])
               for a, b in zip(prev[2:], curr[2:]))


def peak(series):
    return max(max(frame[:2]) for frame in series)


def compare(folder):
    old, new = [read(folder / (name+'.csv')) for name in ('before', 'after')]
    assert old.keys() == new.keys()
    table = csv.writer(sys.stdout, lineterminator='\n')
    table.writerow(('utug', 'beat', 'time_s', 'lead', 'freed', 'moving', 'hz',
                    'hand_before_cm', 'hand_after_cm', 'first_after_cm', 'last_after_cm',
                    'face_before', 'face_after'))
    for key, frames in new.items():
        before = old[key]
        hz = int(key[-1])
        assert before[0] == frames[0], key
        assert step(frames) <= step(before) + .00001, key
        for i, frame in enumerate(frames):
            if i/hz >= .24:
                assert not any(frame[2:]), key
            if i/hz >= .115:
                assert not any(frame[-2:]), key
            if i:
                for a, b in zip(frames[i-1][2:], frame[2:]):
                    assert abs(b) <= abs(a) and a*b >= 0, key
            # Часы выражения не зависят от частоты обновления сетки.
            if i % (hz//30) == 0:
                ref = new[key[:-1]+('30',)][i*30//hz]
                assert max(abs(x-y) for x, y in zip(ref[2:], frame[2:])) < .00003
        # Дистанция последнего шага сравнима только через такт после конца.
        assert before[-1] == frames[-1], key
        assert peak(frames) <= peak(before) + .00001, key
        if peak(before) > 5:
            assert peak(frames) < .9*peak(before), key
        if step(before) > .1:
            assert step(frames) < .55*step(before), key
        table.writerow((*key, peak(before), peak(frames), max(frames[1][:2]),
                        max(frames[-2][:2]), round(step(before), 5), round(step(frames), 5)))


if __name__ == '__main__':
    compare(Path(sys.argv[1]))
