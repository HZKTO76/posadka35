"""№70. Сверка C++ четырёх маршрутов и контактные листы из кадров Blender."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == HZ * 52
    air = 4680 if plan == 2 else 4260
    changes = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert 568 <= int(row["cut"]) <= 583
        assert int(row["item"]) == (1 if tick < 2160 else 2)
        assert int(row["seen"]) == (0 if tick < 2064 else 1 if tick < 3024 else 3)
        assert int(row["pick"]) == (0 if tick < 4080 else 1 if plan < 3 else 2)
        assert int(row["sent"]) == (0 if tick < air else (1, 2, 1, 3)[plan-1])
        talk = phase in (1, 3, 5) or 4140 <= tick < 4428 and plan == 2 or air+288 <= tick < air+1440
        assert bool(row["speaker"]) == talk
        assert bool(row["line"]) == (talk or air <= tick < air+288)
    path = [(0, 1), (1152, 2), (1200, 3), (2064, 2), (2160, 3), (3024, 4),
            (3120, 5), (3984, 6), (4080, 7)]
    if plan == 2:
        path += [(4140, 8), (4500, 7)]
        assert "лапки" in rows[4140]["line"]
    assert changes == path + [(air, 9), (air+1440, 10)]
    assert rows[air]["line"] == ("Началась запись на телефон" if plan == 4 else "Щёлкнула кнопка эфира")
    assert (rows[864]["speaker"] == "БПАНЧИК") == (plan == 1)
    assert rows[3120]["speaker"] == "ЦАРЁВ"
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    with (dest / "midnight-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "item", "seen", "sent", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values
    shots = [(1.25, "После «Сосен»   /   Бокс 35"), (8.2, "Громкая связь   /   Заявка из города"),
             (19.34, "Сколько в кассе"), (27.5, "«Меня батя на плечах…»"),
             (35.91, "Утюг и Царёв выходят в эфир"), (38.85, "«Харовск, это Царь»")]
    sheet("№70   /   Заявки до полуночи", [(root / f"t{t:.2f}.jpg", label) for t, label in shots],
          dest / "Midnight.jpg")
    pairs = []
    for t, text in ((1.25, "Гараж"), (11.22, "Заявки"), (35.91, "Пульт")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№70   /   Слои сцены", pairs, dest / "Layers.jpg")
    forks = [("t3.50", "Утюг про талон из «Сосен»"), ("t29.53", "«На парад водил. Помню»"),
             ("miss35.65", "Промах   /   «Не могу, у меня лапки»"), ("t39.41", "По просьбе Царёва помогает Утюг"),
             ("t35.91", "Эфир вживую"), ("t35.94", "Голосовое в чат")]
    sheet("№70   /   Реакции и выбор", [(root / (name+".jpg"), text) for name, text in forks],
          dest / "Choices.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
    if len(sys.argv) == 4:
        # Опциональный каталог кадров до правки. Одинаковые отметки первого маршрута.
        shots = [(Path(sys.argv[i]) / f"t{t:.2f}.jpg", label)
                 for t, before, after in ((3.5, "Утюг   /   край кадра", "Больше места над головой"),
                                          (5.9, "Царёв   /   наклон", "Поправка высоты камеры"),
                                          (27.5, "Разговор   /   кисти на весу", "Руки опущены"))
                 for i, label in ((3, before), (1, after))]
        sheet("№70   /   До и после", shots, Path(sys.argv[2]) / "Framing.jpg")
