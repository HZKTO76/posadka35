"""Сверить все прогоны игрового ввода №41 из ChapterMode на 30, 60 и 120 Гц."""
from collections import defaultdict
import csv
from pathlib import Path
import sys


def check(folder):
    records = defaultdict(dict)
    with (folder / "duet-runs.csv").open(encoding="utf-8", newline="") as source:
        rows = csv.DictReader(source)
        for raw in rows:
            assert None not in raw and all(raw.values())
            row = {k: int(v) for k, v in raw.items()}
            hz, plan, hero, pick, edit, method = (
                row[k] for k in ("hz", "plan", "utug", "pick", "edit", "method"))
            assert hz in (30, 60, 120) and 1 <= plan <= 6 and hero in (0, 1)
            assert 1 <= pick <= 2 + (plan > 2) and edit in (1, 2)
            assert 0 <= method <= 2 and row["misses"] == int(method > 0)
            assert row["play_frames"] * 10 == hz * (64 if pick == 1 else 80)
            assert row["ready_frames"] * 10 == hz * 8 and row["call_frames"] * 10 == hz * 32
            assert row["joint_call"] == row["extra42"] == int(edit == 1)
            assert 0 < row["slot"] <= 128
            for i, column in enumerate(("first_frame", "second_frame", "third_frame")):
                if pick == 1:
                    assert not method and row[column] == -1
                elif method == 2:
                    assert row[column] == 6 * (i + 1) * hz
                else:
                    # Первая или последняя разрешённая граница окна.
                    assert 10 * (row[column] + method) == (8 + 13 * i + method * 5) * hz
            case = records[plan, hero, pick, edit, method]
            assert hz not in case
            case[hz] = tuple(row[k] for k in ("miss_at", "misses", "slot", "extra42"))
    assert len(records) == 144
    for key, rates in records.items():
        assert set(rates) == {30, 60, 120} and len(set(rates.values())) == 1, key
    print("Duet 30/60/120 Hz, 432 runs, 144 matching histories.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
