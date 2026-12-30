"""№38 «По чеку». Сравнение прогонов ChapterMode с разными частотами ввода.
  python3 -B Tests/MarketRates.py Saved/Chapters
"""
import csv
from itertools import product
from pathlib import Path
import sys


HZ = (30, 60, 120)
FIELDS = ("hz", "clue", "partner", "pick", "method", "seen", "wrong", "slot",
          "pressed_frame", "misses", "ready_frames", "thermos39", "compare40", "extra41")


def check(folder):
    with (folder/"market-runs.csv").open(encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source)
        assert tuple(reader.fieldnames) == FIELDS
        rows = []
        for row in reader:
            assert None not in row and all(row.values())
            rows.append({k: int(v) for k, v in row.items()})
    assert len(rows) == 126
    expected = {(c, u, k, m) for c, u, k, m in product(range(1, 4), range(2), range(1, 4), range(3))
                if k != 3 or c == 3}
    histories = {}
    for r in rows:
        key = tuple(r[k] for k in ("clue", "partner", "pick", "method"))
        hz = r["hz"]
        rates = histories.setdefault(key, {})
        assert key in expected and hz in HZ and hz not in rates, r
        rates[hz] = r
        clue, _, pick, method = key
        assert r["seen"] == 7 and r["wrong"] == 2 and 0 < r["slot"] <= 128, r
        assert r["misses"] == int(method != 0)
        # Первое нажатие при открытии окна, повтор за кадр до закрытия,
        # помощь напарника после восьми секунд. Отсчёт от начала попытки.
        assert r["pressed_frame"] == (21*hz//10, 35*hz//10-1, 8*hz)[method], r
        assert r["ready_frames"] == (85*hz+99)//100, r
        assert r["thermos39"] == (clue == 1) and r["compare40"] == (pick != 1), r
        assert r["extra41"] == (clue == 2 or pick != 1), r

    assert set(histories) == expected
    for key, rates in histories.items():
        assert set(rates) == set(HZ)
        fixed = [k for k in FIELDS if k not in ("hz", "pressed_frame", "ready_frames")]
        assert len({tuple(r[k] for k in fixed) for r in rates.values()}) == 1, key
    print(f"Market 30/60/120 Hz: {len(rows)} trials, {len(histories)} matching histories, "
          f"max slot {max(r['slot'] for r in rows)} bytes, "
          f"{sum(r['compare40'] for r in rows)} comparisons at #40, "
          f"{sum(r['extra41'] for r in rows)} extra choices at #41.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
