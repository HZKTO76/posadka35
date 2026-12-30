"""№37. Согласованность журнала, игрового времени, сцены и привязок на трёх частотах."""
import csv
from pathlib import Path
import sys
from itertools import product

ROOT = Path(sys.argv[1])
HZ = (30, 60, 120)


def read(name, count):
    with (ROOT/f"warm-{name}.csv").open(encoding="utf-8", newline="") as source:
        rows = list(csv.DictReader(source))
    assert len(rows) == count and all(None not in r and all(r.values()) for r in rows), name
    return rows


def grouped(data, keys, size):
    buckets = {}
    for r in data:
        key = tuple(int(r[k]) for k in keys)
        rates = buckets.setdefault(key, {})
        hz = int(r["hz"])
        assert hz not in rates
        rates[hz] = r
    assert len(buckets) == size and all(set(g) == set(HZ) for g in buckets.values())
    return buckets


def total(rows, key):
    return sum(int(r[key]) for r in rows)


runs = read("runs", 216)
choices = grouped(runs, ("debt", "poster", "pick", "method"), 72)
assert set(choices) == {(d, p, k, m) for d, p, k, m in product(range(1, 4), range(1, 4), range(1, 4), range(3))
                        if d != 2 or k != 3}
for (_, _, k, _), rates in choices.items():
    assert len({tuple(v for field, v in r.items() if field != "hz") for r in rates.values()}) == 1
    r = rates[30]
    assert int(r["hits"]) == 1+(k == 3)
    assert tuple(int(r[f]) for f in ("thermos39", "refund41", "team54")) == tuple(int(i == k) for i in (1, 2, 3))
    assert 0 < int(r["slot"]) <= 128

world = grouped(read("world", 18), ("order37", "retry"), 6)
mask = 0
worst = 0
for (_, retry), rates in world.items():
    assert len({r["shots_hex"] for r in rates.values()}) == 1
    mask |= int(rates[30]["shots_hex"], 16)
    for hz, r in rates.items():
        assert int(r["cuts"]) == 10 + 2*retry
        assert int(r["kasper_speaking_frames"]) == round(9.8*hz)
        assert abs(int(r["marked_frames"])/hz-3.85) < 2/hz
    times = [int(r["frames"])/hz for hz, r in rates.items()]
    # Каждое дискретное нажатие и проверка готовности могут добавить кадр.
    worst = max(worst, max(times)-min(times))
assert mask == 0x1fff and worst <= 5/30

actors = read("cast", 9)
grouped(actors, ("plan",), 3)
samples = [r for r in actors if int(r["samples"])]
assert total(actors, "poses") == 30240 and total(samples, "samples") == 1440
assert all(float(r["gap_cm"]) > 0 and float(r["lens_cm"]) > 23 for r in samples)
guest = read("kasper", 18)
grouped(guest, ("pick", "retry"), 6)
assert all(float(r["table_cm"]) > 1 and float(r["torso_cm"]) > 2 for r in guest)
hud = read("directions", 288)
grouped(hud, ("choice2", "poster", "pick", "width", "height"), 96)
assert total(hud, "pins") == 1440 and total(hud, "bearings") == 9216

sound = {r["name"]: r for r in read("sound", 8)}
for name, times in (("Beat", (1000, 2500)), ("Cancel", (800, 1600))):
    assert tuple(int(sound[name][k]) for k in ("cue1_ms", "cue2_ms")) == times
assert all(0 < int(r["peak"]) < 32767 and int(r["duration_ms"])*48 == int(r["frames"]) for r in sound.values())
paths = read("paths", 1104)
assert all(int(r["ending_mask"], 16) == 0x3ff for r in paths) and total(paths, "finals") == 28704
road, = read("road", 1)
assert int(road["parking_poses"]) == len(read("stops", 33)) and int(road["exits"]) == 66
print(f"Warm 30/60/120 Hz: {len(choices)} equal histories, {mask.bit_count()} shots, "
      f"max duration spread {worst*1000:.1f} ms, {total(guest, 'frames')} guest poses, "
      f"{total(hud, 'frames')} HUD frames, {len(paths)} paths, {total(paths, 'finals')} endings. "
      f"r02={sound['Beat']['r02']}")
