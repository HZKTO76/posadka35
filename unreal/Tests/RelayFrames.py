"""Четыре прогона №71. Сверяем выбор, паузу, микрофоны и планы C++ перед сборкой листов."""
import csv
from pathlib import Path
import sys

from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 47*HZ
    found = (1416, 2136, 2088, 1416)[plan-1]
    answer = found + 1536
    changes = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert 584 <= int(row["cut"]) <= 599
        assert int(row["code"]) == (1, 2, 3, 2)[plan-1]
        if phase == 3:
            assert (row["code"] != row["band"]) == (plan == 2 and tick < 1560)
        assert int(row["locked"]) == (tick >= found)
        assert int(row["pick"]) == (0 if tick < answer else 1 if plan < 3 else 2)
        speech = phase in (1, 5) or (phase == 4 and tick < 1848) or answer+288 <= tick < answer+1728
        assert bool(row["speaker"]) == speech
        assert bool(row["line"]) == (speech or phase == 7)
    path = [(0, 1), (1152, 2), (1200, 3)]
    if plan == 2:
        path += [(1560, 4), (1872, 2), (1920, 3)]
    if plan == 3:
        path += [(1560, 4), (1872, 3)]
    assert changes == path + [(found, 5), (found+1440, 6), (answer, 7), (answer+1728, 8)]
    assert rows[found+1152]["speaker"] == "АНТОН"
    assert rows[answer]["line"] == ("Щёлкнула клавиша передачи" if plan < 3 else "Утюг включил запись")
    assert rows[answer+864]["speaker"] == ("ЦАРЁВ" if plan < 3 else "БПАНЧИК")
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    assert {int(row["cut"]) for route in routes for row in route} == set(range(584, 600))
    with (dest / "relay-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "band", "code", "locked", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values
    shots = [(1.1, "«Сосны»    /    Пусто у сетки"), (8.38, "«Лови мои два стука»"),
             (10.38, "Царёв настраивает приёмник"), (11., "Первый удар рукой по стойке"),
             (22.6, "Антон по рации    /    «Утюг, летишь со мной»"), (33.4, "Царёв    /    «Друг. Я ему друг»")]
    sheet("№71   /   Слишком громко", [(root / f"t{t:.2f}.jpg", label) for t, label in shots],
          dest / "Relay.jpg")
    pairs = []
    for t, text in ((1.1, "Проходная"), (10.38, "Настройка"), (24.99, "Передача")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№71   /   Слои сцены", pairs, dest / "Layers.jpg")
    forks = [(24.99, "Царёв перебивает Антона"), (25.04, "Утюг включает запись"),
             (27.80, "«Антон! Он тут при чём?»"), (28.2, "«А если я откажусь?»"),
             (37.8, "«Я сам решу, брат»"), (38.1, "«Бпанчик, я записал»")]
    sheet("№71   /   Два ответа", [(root / f"t{t:.2f}.jpg", text) for t, text in forks],
          dest / "Choices.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
    if len(sys.argv) == 4:
        first, scene = Path(sys.argv[3]), Path(sys.argv[1])
        shots = [(first/"t11.00.jpg", "Кисть у нижней кромки"),
                 (scene/"t11.00.jpg", "Виден весь жест"),
                 (first/"glare.jpg", "Светлая маркировка    /    блик над цифрой 2"),
                 (scene/"t11.70.jpg", "Тёмная печать    /    та же камера"),
                 (first/"t22.60.jpg", "Известие о полёте    /    первая проба"),
                 (scene/"t22.60.jpg", "Утюг смотрит на друга")]
        sheet("№71   /   До и после", shots, Path(sys.argv[2]) / "Framing.jpg")
