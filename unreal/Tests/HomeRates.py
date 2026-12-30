"""№34. Сверка исходов, назначения ролей, камеры, подсказок и времени."""
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])


def rows(name):
    with (root / f"home-{name}.csv").open(encoding="utf-8") as src:
        return list(csv.DictReader(src))


trips = rows("runs")
rates = {30, 60, 120}
groups = {}
for row in trips:
    hz = int(row.pop("hz"))
    group = groups.setdefault(tuple(row.values()), set())
    assert hz not in group
    group.add(hz)
    assert (row["pilot"] == row["driver35"]) == (row["fired"] == "1")
    assert int(row["slot"]) <= 128
    assert (row["choice"] == "2" and row["rescue20"] == "3") == (row["witness"] == "1")
    assert (row["choice"] == "3") == (row["proof44"] == "1")
assert len(groups) == 76 and all(group == rates for group in groups.values())
assert len(trips) == 228 and sum(t["witness"] == "1" for t in trips) == 36
paths = rows("paths")
assert len(paths) == 114 and sum(int(p["witness"]) for p in paths) == 18
assert sum(int(p["continuations"]) for p in paths) == 504
world = rows("world")
assert len(world) == 18
for choice in ("1", "2", "3"):
    for retry in ("0", "1"):
        shots = [s for s in world if s["choice"] == choice and s["retry"] == retry]
        assert {int(s["hz"]) for s in shots} == rates
        assert len({(s["cuts"], s["shots_hex"]) for s in shots}) == 1
        assert len({int(s["door_light"]) / int(s["hz"]) for s in shots}) == 1
        duration = [int(s["frames"]) / int(s["hz"]) for s in shots]
        assert max(duration) - min(duration) <= 2/30
views = rows("directions")
assert len(views) == 27
for key in ("bearings", "pins", "frames", "lit"):
    print(key, sum(int(v[key]) for v in views))
print(f"HomeRates: {len(groups)} x 3, {len(paths)} decisions, {len(views)} HUD cases")
