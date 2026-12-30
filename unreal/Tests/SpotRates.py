"""Сверка решений, ритма, постановки и зазоров №36 на трёх частотах."""
import csv
from collections import Counter
from pathlib import Path
import sys

base = Path(sys.argv[1])


def rows(name, size):
    with (base / f"spot-{name}.csv").open(encoding="utf-8") as f:
        table = list(csv.DictReader(f))
    assert len(table) == size, name
    return table


def compare(items, fields):
    group = Counter()
    for row in items:
        hz = int(row["hz"])
        assert hz in (30, 60, 120)
        group[hz, tuple(row[col] for col in fields.split())] += 1
    assert all(count == 1 for count in group.values())
    for _, key in group:
        assert all((hz, key) in group for hz in (30, 60, 120))


runs = rows("runs", 108)
for r in runs:
    hz = int(r["hz"])
    guest = r["show36"] == "1"
    assert int(r["crew47"]) == (guest and r["order35"] != "2")
    assert int(r["save56"]) == guest and int(r["garage59"]) == 2000000 + 50000*guest
    assert int(r["slot"]) <= 128
    r["edge"] = "late" if int(r["frame1"]) > hz else "early"
    for i, beat in enumerate((1., 2.5, 4.), 1):
        frame = int(r[f"frame{i}"])
        if i == 2 and int(r["assist"]):
            assert frame == beat*hz
        elif r["edge"] == "late":
            assert frame+1 == round((beat+.2)*hz)
        else:
            assert frame == round((beat-.2)*hz)
compare(runs, "order35 pilot show36 assist edge crew47 save56 garage59")
world = rows("world", 36)
compare(world, "order35 show36 retry cuts shots_hex")
for r in world:
    assert int(r["shots_hex"], 16) == (0x7ff if int(r["retry"]) else 0x77f)
    assert min(int(r[k]) for k in ("flash_frames", "low_frames")) > 0
for retry in ("0", "1"):
    times = [int(r["frames"])/int(r["hz"]) for r in world if r["retry"] == retry]
    assert max(times)-min(times) <= .07
cast = rows("cast", 9)
compare(cast, "plan")
assert all(float(r["frame_ratio"]) < .91 for r in cast)
hud = rows("directions", 72)
compare(hud, "order35 pick width height pins bearings")
for r in hud:
    assist = r["pick"] == "2"
    assert int(r["lit"]) == (36 if assist else 48)*int(r["hz"])//30
    assert int(r["assisted_frames"]) == (39 if assist else 0)*int(r["hz"])//30
brakes = rows("brake", 12)
gap = min(float(r["first_contact_cm"]) for r in brakes)-5.5
clearance = min(float(r["body_z"]) for r in brakes)+.4-5.5
assert gap > 2.0 and clearance > 4.0 and len(set(r["brake"] for r in brakes)) == 12
assert {r["part"] for r in rows("set", 3)} == {"stage", "host", "guest"}
audio = rows("sound", 5)
assert [int(audio[1][f"cue{i}_ms"]) for i in range(1, 4)] == [1000, 2500, 4000]
assert all(int(r["peak"]) < 30000 for r in audio)
assert min(float(r["parallel_gap_m"]) for r in rows("stops", 45)) > .12
assert min(float(r["building_gap_m"]) for r in rows("road", 2)) > 7.
print("SpotRates: 108 shows, 36 stage runs, 72 HUD cases, 30/60/120 Hz")
print("Frames", sum(int(r["frames"]) for r in world), "poses", sum(int(r["poses"]) for r in cast))
print(f"After 55 mm travel, arch gap {gap:.3f} cm, body clearance {clearance:.3f} cm")
