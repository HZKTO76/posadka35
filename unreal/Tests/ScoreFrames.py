"""№66. Проверить обе постановки на дорожках C++ и собрать кадры Blender."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert len(rows) == HZ * 52
    changes = []
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["tick"]) == tick and 480 <= int(row["cut"]) < 506
        assert int(row["copy"]) == plan and not int(row["help"])
        assert int(row["pick"]) == (plan if tick >= 4956 else 0)
        assert bool(row["line"]) == bool(row["speaker"]) and None not in row
        if phase == 4:
            assert not row["line"] and int(row["hit"]) == int(tick >= 2520)
        if phase == 9 and row["speaker"] == "ЦАРЁВ":
            assert plan == 1
    assert changes == [(0, 1), (1152, 2), (1260, 3), (2124, 2), (2232, 4),
                       (2808, 6), (3672, 7), (4824, 8), (4956, 9), (6108, 10)]
    return rows


def run(root, dest):
    samples = ((1., "В боксе Антона"), (9.95, "Пропуск и рычаг"),
               (11.75, "Семнадцатый. Мой младший."), (19.65, "Утюг берёт переноску"),
               (21.63, "Трещина у шва"), (44.65, "Царёв берёт трубку"))
    routes = [read(root, plan) for plan in (1, 2)]
    with (dest / "score-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "lit", "hit", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values
    sheet("№66   /   Старые счёты", [(root / f"t{t:.2f}.jpg", note) for t, note in samples],
          dest / "Score.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
