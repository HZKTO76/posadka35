"""№73. Проверяем последовательность кадров C++ до сборки листов Blender."""
import csv
from pathlib import Path
import sys
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 45*HZ
    cut = 1104 if plan % 2 else 1248
    call = 2544 if plan == 4 else 2304
    exit_side = 1 if plan % 2 else 2
    pick = 1 if plan <= 2 else 2
    changes = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["exit"]) == exit_side
        assert int(row["pick"]) == (pick if tick >= 3744 else 0)
        assert int(row["mute"]) == (0 if tick < cut else 1 if plan % 2 else 2)
        assert int(row["side"]) == (0 if tick < 2160 else 1 if plan == 4 and tick < 2400 else exit_side)
    path = [(0, 1), (864, 2), (960, 3), (cut, 4), (cut+864, 5), (2160, 6)]
    if plan == 4:
        path += [(2304, 5), (2400, 6)]
    assert changes == path + [(call, 7), (call+1152, 8), (3744, 9), (5184, 10)]
    assert rows[cut+288]["speaker"] == "БПАНЧИК"
    assert ("не гнал" in rows[cut+288]["line"]) == bool(plan % 2)
    assert rows[call+288]["line"].startswith("Три выстрела")
    assert rows[call+576]["speaker"] == "ЦАРЁВ"
    assert all(row["speaker"] != "БПАНЧИК" for row in rows[call+288:])
    assert rows[4608]["line"] == "Ветер бьёт по сетке"
    return rows


def run(root, dest):
    routes = [read(root, plan) for plan in range(1, 5)]
    assert {int(row["cut"]) for route in routes for row in route} == set(range(616, 632))
    with (dest / "apron-cuts.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        fields = ("phase", "cut", "mute", "side", "exit", "pick", "speaker", "line")
        writer.writerow(("plan", "seconds", *fields))
        for plan, rows in enumerate(routes, 1):
            previous = None
            for tick, row in enumerate(rows):
                values = tuple(row[k] for k in fields)
                if values != previous:
                    writer.writerow((plan, f"{tick/HZ:.3f}", *values))
                    previous = values

    def board(name, title, frames):
        sheet("№73   /   "+title, [(root / f"t{t:.2f}.jpg", label) for t, label in frames],
              dest / (name+".jpg"))

    board("Apron", "Музыку выключи", [
        (1.2, "Перрон    /    Царёв за пультом"), (9.45, "Царёв прерывает свой мешап"),
        (12.46, "«Бате скажи… Я не гнал»"), (21.93, "Выстрелы за сеткой"),
        (27.94, "«Царь… Погибли. Все трое»"), (39.42, "В наушниках только ветер")])
    board("Choices", "Два выхода", [
        (8.35, "Пульт    /    До сигнала"), (8.94, "Пора выключить музыку"),
        (19.08, "Механик успел выйти    /    Налево"), (21.10, "Без механика    /    Направо"),
        (32.35, "«Бригаду за сетку. Бегом!»"), (32.42, "«Кинул точку. Забирайте»")])
    pairs = []
    for t, text in ((1.20, "Перрон"), (9.45, "Кнопка"), (19.08, "Знак")):
        pairs.append((root / f"base{t:.2f}.jpg", f"{text}    /    без реквизита"))
        pairs.append((root / f"t{t:.2f}.jpg", f"{text}    /    в сборе"))
    sheet("№73   /   Слои сцены", pairs, dest / "Layers.jpg")


if __name__ == "__main__":
    run(Path(sys.argv[1]), Path(sys.argv[2]))
    if len(sys.argv) == 4:
        first, scene = Path(sys.argv[3]), Path(sys.argv[1])
        pairs = []
        for t, before, after in [(19.08, "Стойка перед указателем", "Видны оба выхода"),
                                 (34.81, "Голова закрывает стрелку", "Стрелка остаётся в кадре"),
                                 (39.42, "Микрофон перед лицом", "Крупный план Царёва")]:
            pairs.extend([(first/f"t{t:.2f}.jpg", before), (scene/f"t{t:.2f}.jpg", after)])
        sheet("№73   /   До и после", pairs, Path(sys.argv[2]) / "Framing.jpg")
