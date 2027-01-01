"""№77. Сверка игровых тактов, проверка экспозиции и сборка листов из Blender."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageStat
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 39*HZ
    cuts = set()
    actors = {679: "УТЮГ", 680: "ЦАРЁВ", 681: "ВИКА", 683: "ВИКА", 684: "ВИКА",
              685: "ВИКА", 686: "УТЮГ", 688: "ЦАРЁВ", 689: "АНТОН", 690: "АНТОН",
              692: "УТЮГ", 693: "ВИКА", 694: "УТЮГ", 695: "УТЮГ", 697: "ЦАРЁВ"}
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        assert int(row["public"]) == (plan == 2)
        assert int(row["family"]) == (plan == 3)
        muted = plan in (2, 3) and tick > 1152
        assert int(row["muted"]) == muted
        assert float(row["window"]) == (1128 <= tick < 1212 and not muted)
        assert int(row["pick"]) == ((1 if plan <= 2 else 2) if tick >= 2520 else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        assert actors.get(cut, "") == row["speaker"]
    assert (684 in cuts) == (plan in (1, 4))
    assert (690 in cuts) == (plan <= 2)
    assert (694 in cuts) == (plan == 3)
    return cuts


def run(root, out, first=None, fixed=None):
    assert set.union(*(read(root, plan) for plan in range(1, 5))) == set(range(679, 699))

    def view(t):
        path = root / f"t{t:.2f}.jpg"
        with Image.open(path) as img:
            lum = img.convert("L")
            assert lum.getextrema()[1] > 60 and 10 < ImageStat.Stat(lum).mean[0] < 242, path
        return path

    def board(name, title, frames):
        sheet("№77    /    "+title, [(view(t), label) for t, label in frames], out / (name+".jpg"))

    board("Lot", "Лот без цены", [
        (1.40, "Утюг    /    «Прости, что шнур выдернул»"),
        (3.86, "Царёв    /    «Тише. Там Вика»"),
        (6.50, "Вика    /    «Диск тому, кто больше даст»"),
        (9.54, "До нажатия    /    Телефон вибрирует"),
        (9.76, "Царёв успевает отключить звук"),
        (18.00, "Утюг    /    «Царь, ты слышал? Капитану»")])
    board("Choices", "Цена промедления", [
        (12.58, "При промахе    /    Шаги за дверью"),
        (19.85, "Позвонить Антону или дослушать"),
        (24.59, "Сразу    /    «Поздно, Царь. Они у двери»"),
        (27.72, "Антон    /    «В студии… считалку оставлю…»"),
        (25.20, "Дослушать    /    «Про Витю записал. Вот»"),
        (30.53, "Короткие гудки. Ответа нет")])
    if first:
        pairs = []
        for t, before, after in [
                (3.86, "Тесный кадр", "Взгляд и жест Царёва"),
                (18., "Взгляд мимо друга", "Реакция на слова Вики"),
                (24.59, "Пропал экран", "Вызов Антона")]:
            pairs += [(first / f"t{t:.2f}.jpg", "До    /    "+before), (view(t), "После    /    "+after)]
        sheet("№77    /    Постановка и ракурсы", pairs, out / "Contact.jpg")
    if fixed:
        pairs = []
        for t, label in [(9.76, "Касание кнопки"), (18., "Взгляд Утюга"), (25.20, "Улика для Ромы")]:
            pairs.extend([(fixed / f"t{t:.2f}.jpg", "До    /    "+label), (view(t), "После    /    "+label)])
        sheet("№77    /    Одна камера", pairs, out / "Locked.jpg")


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
