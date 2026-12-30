"""Матрица водителей, окон, запасных путей и состояния после звонка."""
import csv
from pathlib import Path
import sys

root = Path(sys.argv[1])


def rows(report):
    with (root / ("familiar-" + report + ".csv")).open(encoding="utf-8") as source:
        return list(csv.DictReader(source))


trips = rows("runs")
assert len(trips) == 180
cases = {}
for trip in trips:
    hz = int(trip.pop("hz"))
    key = tuple(trip.values())
    assert hz not in cases.setdefault(key, set())
    cases[key].add(hz)
assert len(cases) == 60 and all(group == {30, 60, 120} for group in cases.values())
assert sum(int(t["relay"]) for t in trips) == 72
assert all((int(t["style"]) >= 2) == (t["driver"] != t["end_driver"]) for t in trips)
assert all((int(t["style"]) >= 3) == bool(int(t["relay"])) for t in trips)
shots = rows("call")
assert len(shots) == 960
assert [int(s["frame"]) for s in shots if s["event"] == "1"] == [0, 120, 312, 444, 504, 744, 900]
assert [int(s["frame"]) for s in shots if s["key"] != "-"] == [0, 312, 444, 504, 744, 900]
assert all((s["driver"] == "1") == (i < 444) and int(s["frame"]) == i for i, s in enumerate(shots))
assert all(s["book"] == shots[0]["book"] for s in shots[:900])
assert all(s["book"] == "R/" + shots[0]["book"][:-1] + "2." for s in shots[900:])
ways = rows("paths")
assert {int(w["exit"]) for w in ways} == set(range(7))
assert all(w["relay"] == w["loans35"] for w in ways)
views = rows("directions")
assert all(int(v["exits"]) == 7 for v in views)
for key in ("listen_lit", "answer_lit"):
    assert all(abs(int(v[key]) - .44 * int(v["hz"])) < 1. for v in views)
print(f"FamiliarRates: {len(cases)} x 3, {len(ways)} replies, "
      f"{sum(int(v['frames']) for v in views)} HUD frames, 7 exits")
