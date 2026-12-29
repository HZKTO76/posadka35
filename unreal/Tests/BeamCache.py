"""Сводка двух серий ABBA/BAAB. python3 Tests/BeamCache.py каталог > Cost.csv"""
import csv
import math
from pathlib import Path
import sys

RATES = (30, 60, 120)
FRAMES = [(0, hz, trial, frame) for trial in range(1, 6) for hz in RATES
          for frame in range(1, 3 * hz // 5 + 1)]
TICKS = [(run, tick) for run in range(1, 13)
         for tick in (*range(1, 33), *range(57, 73))]
PHASES = ("soft", "panels", "grid", "total")


def load(path, expected, header):
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.reader(stream)
        if next(reader, []) != header.split():
            raise ValueError(f"{path}: неверные поля")
        for row, key in zip(reader, expected, strict=True):
            if len(row) != len(header.split()) or tuple(map(int, row[:len(key)])) != key:
                raise ValueError(f"{path}:{reader.line_num}: нарушен порядок замеров")
            numbers = tuple(map(float, row[len(key):]))
            if not all(math.isfinite(x) and x >= 0 for x in numbers):
                raise ValueError(f"{path}:{reader.line_num}: неверное значение")
            yield numbers


def summary(version, label, hz, values):
    times = sorted(values)
    count = len(times)
    quantiles = [round(times[math.ceil(count * q) - 1], 4) for q in (.5, .95, .99, 1)]
    missed = sum(x > 1000 / hz for x in times) if label == "total" else ""
    return [version, label, hz, count, "ms", *quantiles, missed]


def compare(folder):
    reference = None
    for version, runs in (("old", (1, 4, 6, 7)), ("new", (2, 3, 5, 8))):
        samples = {hz: [] for hz in RATES}
        ticks = []
        for n in runs:
            chain = folder / version / f"chain{n}.csv"
            frames = load(chain, FRAMES, "baseline hz trial frame soft_ms panels_ms grid_ms total_ms")
            for (_, hz, trial, frame), row in zip(FRAMES, frames, strict=True):
                if abs(sum(row[:3]) - row[3]) > .0000021:  # округление четырёх полей до 1 нс
                    raise ValueError(f"{chain}: {hz} Гц, {trial}/{frame}: неверная сумма")
                samples[hz].append(dict(zip(PHASES, row)))
            tail = folder / version / f"tail{n}.csv"
            rows = list(load(tail, TICKS, "run step broken elapsed_us process_us"))
            broken = [r[0] for r in rows]
            if reference is None:
                reference = broken[:48]
            if broken != reference * 12 or reference[-1] != 51:
                raise ValueError(f"{tail}: изменились разрывы связей")
            ticks.extend(rows)
        for hz in RATES:
            for key in ("total", "soft", "grid", "panels"):
                yield summary(version, key, hz, (r[key] for r in samples[hz]))
        for i, key in enumerate(("elapsed", "process"), 1):
            yield summary(version, key, 120, (r[i] * .001 for r in ticks))


if __name__ == "__main__":
    result = list(compare(Path(sys.argv[1])))
    output = csv.writer(sys.stdout, lineterminator="\n")
    output.writerow("pass scenario hz steps unit p50 p95 p99 max exceeded".split())
    output.writerows(result)
