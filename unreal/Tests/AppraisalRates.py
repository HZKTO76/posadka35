"""№39 «Бронза не звенит». Проверка журнала ChapterMode на 30, 60 и 120 Гц.
  python3 -B Tests/AppraisalRates.py Saved/Chapters
"""
import csv
from itertools import product
from pathlib import Path
import sys


HZ = (30, 60, 120)
FIELDS = ("hz", "clue", "offer", "pick", "proof", "method", "pressed_frame",
          "misses", "step", "slot", "ready_frames", "options40", "extra41")


def check(folder):
    with (folder / "appraisal-runs.csv").open(encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source)
        assert tuple(reader.fieldnames) == FIELDS
        rows = []
        for row in reader:
            assert None not in row and all(row.values())
            rows.append({k: int(v) for k, v in row.items()})

    # Только «чай» в №37 открывает звонок. Только членство Каспера
    # в команде даёт выбрать третий вариант у вывесок в №38.
    routes = {(c, o, p) for c, o, p in product(range(1, 4), repeat=3)
              if (o != 3 or c == 3) and (p != 3 or c == 1)}
    expected = {(*route, proof, method) for route, proof, method in product(routes, range(2), range(3))}
    assert len(routes) == 16 and len(rows) == 288
    histories = {}
    for row in rows:
        key = tuple(row[k] for k in ("clue", "offer", "pick", "proof", "method"))
        hz = row["hz"]
        rates = histories.setdefault(key, {})
        assert key in expected and hz in HZ and hz not in rates, row
        rates[hz] = row
        clue, offer, _, proof, method = key
        assert row["step"] == (2 if proof else 3) and 0 < row["slot"] <= 128, row
        # Сразу после первого щелчка, за один кадр до пропуска или
        # с поддержкой Утюга после восьми секунд ожидания.
        assert row["pressed_frame"] == (2*hz, 32*hz//10-1, 8*hz)[method], row
        assert row["misses"] == int(method != 0)
        assert row["ready_frames"] == (85*hz+99)//100, row
        assert row["options40"] == 1 + (offer != 1) + proof, row
        assert row["extra41"] == int(clue == 2 or offer != 1 or proof), row

    assert set(histories) == expected
    fixed = [k for k in FIELDS if k not in ("hz", "pressed_frame", "ready_frames")]
    for key, rates in histories.items():
        assert set(rates) == set(HZ)
        assert len({tuple(r[k] for k in fixed) for r in rates.values()}) == 1, key
    print(f"Appraisal 30/60/120 Hz: {len(rows)} trials, {len(histories)} matching histories, "
          f"max slot {max(r['slot'] for r in rows)} bytes, {sum(r['proof'] for r in rows)} tracings, "
          f"{sum(r['extra41'] for r in rows)} extra choices at #41.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
