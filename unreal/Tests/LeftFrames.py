"""№68. Пульт, звонок и два способа передать условный знак. Вход из LeftExport."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == HZ * 36
    changes = []
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["tick"]) == tick and 528 <= int(row["cut"]) <= 548
        assert None not in row and int(row["match"]) == (3, 1, 2, 3)[plan-1]
        assert int(row["playing"]) == (int(row["match"]) if tick >= 960 else 0)
        assert int(row["pick"]) == (min(3, plan) if tick >= 1800 else 0)
        silent = (plan >= 3 and 2376 <= tick < 2664) or (plan != 2 and 2856 <= tick < 3144)
        assert bool(row["line"]) == (phase in (1, 3, 5, 7))
        assert bool(row["speaker"]) == (bool(row["line"]) and not silent)
        if silent:
            assert int(row["cut"]) == (540 if phase == 5 else 544)
    assert changes == [(0, 1), (864, 2), (960, 3), (1536, 2), (1680, 4), (1800, 5)] + (
        [(2664, 7), (3816, 8)] if plan == 2 else [(2664, 6), (2856, 7), (4008, 8)])
    assert rows[960]["speaker"] == "УТЮГ" and rows[1248]["speaker"] == "ЦАРЁВ"
    if plan == 2:
        assert rows[2664]["speaker"] == "УТЮГ" and "Не спрашивай" in rows[3528]["line"]
    else:
        assert rows[2856]["line"] == "Два стука по крыше"
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    with (root / "plan5.csv").open(encoding="utf-8-sig", newline="") as src:
        preview = list(csv.DictReader(src))
    assert len(preview) == 41 * HZ
    assert all(row["phase"] == "4" and row["cut"] == "529" and row["pick"] == "0"
               and not row["speaker"] for row in preview[1704:2400])
    assert preview[2400]["pick"] == "3" and preview[3456]["line"] == "Два стука по крыше"
    routes.append(preview)
    with (dest / "left-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "match", "playing", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values

    shots = ((1.25, "Ночная студия ДК"), (3.50, "В эфире три микрофона со сходки"),
             (8.95, "На третьем входе Утюг"), (21.10, "«Цел? По крыше дай ответ»"),
             (24.27, "Первый удар из машины"), (29.50, "«Два раза по трубе»"))
    sheet("№68   /   Левый канал", [(root / f"t{t:.2f}.jpg", label) for t, label in shots],
          dest / "Left.jpg")
    pairs = []
    for t, text in ((1.25, "Студия"), (8.95, "Фейдер"), (29.50, "Записка")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№68   /   Слои сцены", pairs, dest / "Layers.jpg")
    signals = [(root / f"p{p}_{t}.jpg", f"{label}   /   {t} с")
               for p, label in ((3, "Ворота"), (4, "Бубенец")) for t in ("20.28", "21.08")]
    signals.extend(((root / "t23.62.jpg", "До ответа"), (root / "t24.27.jpg", "Стук по крыше")))
    sheet("№68   /   Сигналы", signals, dest / "Signals.jpg")
    monitor = [(root / f"t{t:.2f}.jpg", name) for t, name in (
        (14.40, "Вход до удара"), (14.70, "Ворота, первый удар"),
        (15.50, "Ворота, второй удар"), (16.70, "Бубенец"),
        (17.50, "После звона"), (23.62, "Линия до ответа"))]
    sheet("№68   /   Местное прослушивание", monitor, dest / "Monitor.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
