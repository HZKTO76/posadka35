"""№33. Сопоставление результатов заездов и переходов на трёх частотах."""
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])


def rows(name):
    with (root / f"checkout-{name}.csv").open(encoding="utf-8") as src:
        return list(csv.DictReader(src))


trips = rows("runs")
rates = {30, 60, 120}
groups = {}
for row in trips:
    hz = int(row.pop("hz"))
    group = groups.setdefault(tuple(row.values()), set())
    assert hz not in group
    group.add(hz)
    assert row["pilot"] != row["driver34"]
    assert int(row["slot"]) <= 128
    assert (row["relay"] == "1" and row["choice"] == "3") == (row["loan"] == "1")
assert len(groups) == 38 and all(group == rates for group in groups.values())
assert len(trips) == 114 and sum(t["choice"] != "1" for t in trips) == 72
paths = rows("paths")
assert len(paths) == 356 and {int(p["exit"]) for p in paths} == set(range(7))
assert sum(int(p["choices33"]) for p in paths) == 1033
assert sum(int(p["loans35"]) for p in paths) == 418
world = rows("world")
assert len(world) == 6
for choice in ("2", "3"):
    shots = [s for s in world if s["choice"] == choice]
    assert {int(s["hz"]) for s in shots} == rates
    assert len({(s["cuts"], s["shots_hex"], s["impact"], s["miss"]) for s in shots}) == 1
    assert len({int(s["lit_courtyard"]) / int(s["hz"]) for s in shots}) == 1
    # После неудачи кнопки нажимаются на первом подходящем кадре.
    durations = [int(s["frames"]) / int(s["hz"]) for s in shots]
    assert max(durations) - min(durations) <= (.25 if choice == "2" else 1/30)
views = rows("directions")
assert len(views) == 171
assert {(v["exit"], v["choice"]) for v in views} == {(t["exit"], t["choice"]) for t in trips}
for key in ("bearings", "map_pins", "lit_frames"):
    print(key, sum(int(v[key]) for v in views))
print(f"CheckoutRates: {len(groups)} x 3, {len(paths)} histories, {len(views)} HUD cases")
