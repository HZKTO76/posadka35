"""Сравнить действия игрока и сохранённые решения №42 при трёх частотах."""
from collections import defaultdict
import csv
from pathlib import Path
import sys


def check(folder):
    records = defaultdict(dict)
    with (folder / "letter-runs.csv").open(encoding="utf-8", newline="") as source:
        for raw in csv.DictReader(source):
            assert None not in raw and all(raw.values())
            row = {k: int(v) for k, v in raw.items()}
            hz, plan, show, joint, pick, method = (
                row[k] for k in ("hz", "plan", "show41", "joint41", "pick", "method"))
            assert hz in (30, 60, 120) and plan in (2, 3) and show in (1, 2)
            assert joint in (0, 1) and 1 <= pick <= 2 + joint
            assert 0 <= method <= 2 and row["misses"] == 2 * (method > 0)
            for action, cue in (("lift", 150), ("pin", 210)):
                # Границы [−0,25, +0,35). При 30 Гц четверть секунды между кадрами.
                first = ((cue - 25)*hz + 99)//100
                last = ((cue + 35)*hz - 1)//100
                tap = (first, last, hz*15)[method]
                end = tap + (75*hz + 99)//100 if method == 2 else (cue+110)*hz//100
                assert row[action+"_frame"] == tap and row[action+"_frames"] == end
            assert row["talk_frames"] == hz * (8 if pick == 3 else 6)
            assert row["ready_frames"] * 10 == hz * 8
            assert row["honest"] == (pick != 2) and row["letter"] == (pick == 3)
            assert 0 < row["slot"] <= 128
            case = records[plan, show, joint, pick, method]
            assert hz not in case
            case[hz] = tuple(row[k] for k in ("misses", "slot", "honest", "letter"))
    assert len(records) == 60
    for key, rates in records.items():
        assert set(rates) == {30, 60, 120} and len(set(rates.values())) == 1, key
    print("Letter 30/60/120 Hz, 180 runs, 60 matching histories.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
