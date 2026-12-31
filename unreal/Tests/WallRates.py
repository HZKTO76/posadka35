"""Сопоставить все серии №43 по меткам каналов, помощи и выданной копии."""
from collections import defaultdict
import csv
from pathlib import Path
import sys


def check(folder):
    records = defaultdict(dict)
    with (folder / "wall-runs.csv").open(encoding="utf-8", newline="") as source:
        for raw in csv.DictReader(source):
            assert None not in raw and all(raw.values())
            row = {k: int(v) for k, v in raw.items()}
            hz, fire, mom, first, copy, method = (
                row[k] for k in ("hz", "fire34", "mother42", "first_channel", "copy", "method"))
            assert hz in (30, 60, 120) and fire in (0, 1) and 1 <= mom <= 3
            assert first in (1, 2) and copy in (1, 2)
            assert 0 <= method <= 2 and row["misses"] == 3*(method > 0)
            for name, cue in (("wall", 21), ("pipe", 21), ("difference", 31)):
                tap = ((cue-2)*hz//10, (cue+3)*hz//10-1, 15*hz)[method]
                end = tap + (3*hz+3)//4 if method == 2 else 5*hz
                assert row[name+"_frame"] == tap and row[name+"_frames"] == end
            assert row["voices_frames"] == hz*8 and row["ready_frames"]*10 == hz*8
            assert row["short_copy"] == (copy == 2) and 0 < row["slot"] <= 128
            case = records[fire, mom, first, copy, method]
            assert hz not in case
            case[hz] = tuple(row[k] for k in ("joint41", "misses", "slot", "short_copy"))
    assert len(records) == 72
    for key, rates in records.items():
        assert set(rates) == {30, 60, 120} and len(set(rates.values())) == 1, key
    print("Wall 30/60/120 Hz, 216 runs, 72 matching histories.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
