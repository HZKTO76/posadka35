"""№67. Сверка хода, реплик и монтажа трёх решений по экспорту C++."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert len(rows) == HZ * 42
    changes = []
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["tick"]) == tick and 506 <= int(row["cut"]) <= 527
        assert int(row["pick"]) == (plan if tick >= 2880 else 0)
        assert bool(row["line"]) == bool(row["speaker"]) == (phase in (1, 4, 6, 7))
        assert None not in row
        assert 0. <= float(row["drop_mm"]) <= int(row["target_mm"]) <= 45
        if phase == 2:
            assert int(row["cut"]) == 510
        if tick == 1800:
            assert float(row["drop_mm"]) > 44.99
    assert changes == [(0, 1), (1152, 2), (1800, 4), (2664, 5), (2880, 6),
                       (3744, 7), (4896, 8)]
    assert rows[4032]["speaker"] == "БПАНЧИК" and "Двоюродный" in rows[4032]["line"]
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in (1, 2, 3)]
    with (dest / "meet-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "target_mm", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values

    shots = ((.4, "Ночной показ на Ворошилова"), (9., "Утюг берётся за пульт"),
             (10., "Порог до первого импульса"), (14.9, "Девять импульсов спустя   /   45 мм"),
             (18.5, "У соперников лопнул кронштейн"), (35.2, "«Мой брат. Двоюродный»"))
    sheet("№67   /   Ниже некуда", [(root / f"t{t:.2f}.jpg", label) for t, label in shots],
          dest / "Meet.jpg")
    pairs = []
    for t, text in ((.4, "Площадка"), (9., "Пульт"), (14.9, "Рейка у порога")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№67   /   Слои сцены", pairs, dest / "Layers.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
