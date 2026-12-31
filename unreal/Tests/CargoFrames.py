"""№72. Сверка монтажа на реальных прогонах и листы проверки Blender Cycles."""
import csv
from pathlib import Path
import sys
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 47*HZ
    pick = 1 if plan % 2 else 2
    after = 3582 if pick == 1 else 3654
    strap = 1 if plan in (1, 4) else 2
    changes = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["strap"]) == (strap if tick >= 1200 else 0)
        assert int(row["pick"]) == (pick if tick >= after else 0)
        assert int(row["mask"]) == (3 if tick >= 2544 else pick if tick >= 2304 else 0)
        assert int(row["side"]) == (pick if 2160 <= tick < 2304 else 3-pick if 2400 <= tick < 2544 else 0)
    assert changes == [(0, 1), (1152, 2), (1200, 3), (2064, 4), (2160, 5), (2304, 4),
                       (2400, 5), (2544, 6), (3408, 7), (3480, 8), (after, 9), (after+1728, 10)]
    assert rows[after]["speaker"] == "УТЮГ"
    assert rows[after+288]["line"] == "Выстрел со стороны перрона"
    assert rows[after+576]["speaker"] == "БПАНЧИК"
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    assert {int(row["cut"]) for route in routes for row in route} == set(range(600, 616))
    with (dest / "cargo-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "strap", "side", "mask", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values

    def board(name, title, frames):
        sheet("№72   /   "+title, [(root / f"t{t:.2f}.jpg", label) for t, label in frames],
              dest / (name+".jpg"))

    board("Cargo", "Чемодан на двоих", [
        (1.19, "«Сосны»    /    Антон подаёт чемодан"), (5.95, "Подмена"),
        (10.84, "Утюг опускает крышку"), (30.95, "«Бпанчик, под крылом!»"),
        (32.58, "Выстрел со стороны перрона"), (33.61, "За стойкой")])
    board("Choices", "Оклик", [
        (9.84, "Трос для механика или для Царёва"), (12.92, "«Механику. Пусть берёт»"),
        (18.55, "Сначала левый замок"), (18.56, "Сначала правый замок"),
        (29.20, "В эфире только двигатель"), (29.70, "Сигнал    /    Окликни Бпанчика")])
    pairs = []
    for t, text in ((1.19, "Ангар"), (5.95, "Открытый кейс"), (18.55, "Прижим")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№72   /   Слои сцены", pairs, dest / "Layers.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
    if len(sys.argv) == 4:
        first, scene = Path(sys.argv[3]), Path(sys.argv[1])
        pairs = []
        for t, before, after in [(10.84, "Край кадра срезает лоб", "Видны лицо и хват"),
                                 (17.5, "Обзор закрыт головой", "Видно оба замка"),
                                 (18.55, "Камера внутри модели", "Нажатие на левый замок")]:
            pairs.extend([(first/f"t{t:.2f}.jpg", before), (scene/f"t{t:.2f}.jpg", after)])
        sheet("№72   /   До и после", pairs, Path(sys.argv[2]) / "Framing.jpg")
