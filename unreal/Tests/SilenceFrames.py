"""№76. Сверка игровых тактов, проверка экспозиции и сборка листов из Blender."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageStat
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 38*HZ
    cuts = set()
    motor = 2 if plan <= 2 else 1
    choice = (3, 2, 3, 1)[plan-1]
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        assert int(row["hurt"]) == (plan <= 2)
        assert int(row["motor"]) == motor
        assert int(row["monitor"]) == (0 if tick < 1068 else 3-motor if tick < 1296 else motor)
        assert abs(float(row["fade"])-min(1, max(0, (tick-1452)/108))) < 1e-6
        assert int(row["pick"]) == (choice if tick >= 2760 else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        if cut in (662, 665, 669, 672):
            assert row["speaker"] == "УТЮГ"
        elif cut in (663, 664, 668):
            assert row["speaker"] == "ЦАРЁВ"
        elif cut in (666, 667, 670, 671, 673, 678):
            assert not row["speaker"]
        else:
            assert 674 <= cut <= 677 and row["speaker"]
    assert (663 in cuts) == (plan <= 2)
    assert (671 in cuts) == (plan == 2)
    assert (672 in cuts) == (plan == 3)
    assert (673 in cuts) == (plan == 1)
    return cuts


def run(root, out, first=None, fixed=None):
    assert set.union(*(read(root, plan) for plan in range(1, 5))) == set(range(662, 679))

    def view(t):
        path = root / f"t{t:.2f}.jpg"
        with Image.open(path) as img:
            lum = img.convert("L")
            assert lum.getextrema()[1] > 60 and 10 < ImageStat.Stat(lum).mean[0] < 242, path
        return path

    def board(name, title, frames):
        sheet("№76    /    "+title, [(view(t), label) for t, label in frames], out / (name+".jpg"))

    board("Silence", "Тишина в эфире", [
        (1.15, "Утюг    /    «Царь, помоги. Рукав заело»"),
        (4.70, "Царёв    /    «С троса капает… А, ключи»"),
        (9.57, "В наушниках    /    Три удара ключей"),
        (12.82, "Царёв убирает гул мотора"),
        (13.66, "Пауза перед вступлением Бпанчика"),
        (22.12, "Решение у пульта")])
    board("Choices", "Кому останется запись", [
        (23.41, "Телефон вернулся с механиком"),
        (27.52, "Царёв    /    «Тот, про первую машину?»"),
        (31.87, "После разговора с отцом стихает гаражный ряд"),
        (26.68, "После огласки Утюг выдернул шнур"),
        (29.80, "Царёв    /    «Я думал, весь ряд его ждёт»"),
        (32.95, "Утюг    /    «Я тоже. Но он их сын»")])
    if first:
        pairs = []
        for t, before, after in [
                (3.41, "Трос за спиной", "Откуда капает вода"),
                (9.57, "Царёв закрыл пульт", "Видны оба канала"),
                (26.68, "Две руки на штекере", "Берегёт правое плечо")]:
            pairs += [(first / f"t{t:.2f}.jpg", "До    /    "+before), (view(t), "После    /    "+after)]
        sheet("№76    /    Постановка и ракурсы", pairs, out / "Contact.jpg")
    if fixed:
        pairs = []
        for t, label in [(19.61, "Просьба Утюга"), (26.15, "Хват штекера"), (26.68, "После рывка")]:
            pairs.extend([(fixed / f"t{t:.2f}.jpg", "До    /    "+label), (view(t), "После    /    "+label)])
        sheet("№76    /    Одна камера", pairs, out / "Locked.jpg")


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
