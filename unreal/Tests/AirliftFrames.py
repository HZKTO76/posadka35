"""№69. Четыре траектории ввода с покадровой сверкой постановки C++."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == HZ * 38
    code = plan if plan < 4 else 1
    pick = 1 if plan % 2 else 2
    stamp = 1152 + 120 * code - 60
    changes = []
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["tick"]) == tick and 549 <= int(row["cut"]) <= 567
        assert None not in row and int(row["code"]) == code
        assert int(row["lit"]) == ((tick-1152)//HZ+1 if phase == 4 else 0)
        assert int(row["copy"]) == (plan != 4 and tick >= stamp)
        assert int(row["pick"]) == (pick if tick >= 2400 else 0)
        assert bool(row["line"]) == (phase in (3, 6, 8))
        assert bool(row["speaker"]) == (bool(row["line"]) and not stamp <= tick < stamp+288)
        if phase == 4:
            assert int(row["cut"]) == 553
    assert changes == [(0, 3), (1152, 4), (stamp, 6), (stamp+864, 7), (2400, 8), (3840, 9)]
    assert rows[stamp]["line"] == ("Окошко закрылось" if plan == 4 else "Щёлкнул перфоратор")
    assert rows[2400]["speaker"] == "УТЮГ"
    assert ("Антон" in rows[2688]["line"]) == (pick == 1)
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    with (dest / "airlift-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "lit", "code", "copy", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values
    shots = ((1.10, "Сосны   /   У окна диспетчера"), (6., "Два билета и касса Низкого таза"),
             (10.68, "Утюг зажимает талон"), (21.35, "«Вот копия. Прячь»"),
             (23.95, "«Антон кинет Низкого»"), (30.9, "Бпанчик предлагает оплатить зал"))
    sheet("№69   /   Без посадочного", [(root / f"t{t:.2f}.jpg", label) for t, label in shots],
          dest / "Airlift.jpg")
    pairs = []
    for t, text in ((1.1, "Ангар"), (6., "Чемодан"), (10.68, "Перфоратор")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№69   /   Слои сцены", pairs, dest / "Layers.jpg")
    forks = []
    for t, a, b in ((13.80, "На копии виден номер рейса", "Диспетчер забрал талон"),
                    (21.35, "Показать копию", "Сменить тему"),
                    (23.50, "Утюг выдаёт замысел Антона", "Бпанчик не верит отговорке")):
        forks.extend(((root / f"t{t:.2f}.jpg", a), (root / f"p4_{t:.2f}.jpg", b)))
    sheet("№69   /   Два решения", forks, dest / "Choices.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
