"""№80. Контроль тактов C++, реплик и рендеров Blender."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageStat
from DuetClip import HZ, ACTOR, TITLE, INK, PAPER, MINT, DIM


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 42*HZ
    cast = ["ЦАРЁВ", "УТЮГ", "ЦАРЁВ", "", "", "ЦАРЁВ", "УТЮГ", "ЦАРЁВ",
            "", "", "", "", "УТЮГ", "ЦАРЁВ", "УТЮГ", "ЦАРЁВ", ""]
    cuts = set()
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        assert int(row["stub"]) == (plan >= 9) and int(row["done"]) == (tick >= 1512)
        caught = plan % 2 and tick > 1224
        shot = (plan-1) % 4 < 2 and tick > 2928
        assert int(row["caught"]) == caught and int(row["shot"]) == shot
        assert float(row["window"]) == ((1200 <= tick < 1296 and not caught) or
                                        (2904 <= tick < 3000 and not shot))
        assert int(row["pick"]) == ((plan-1)//4+1 if tick >= 1680 else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        assert cast[cut-731] == row["speaker"] and bool(row["speaker"]) == bool(row["line"])
        if cut == 743:
            assert ("Пост три" in row["line"]) == shot
        if cut == 746:
            assert ("Уходите" in row["line"]) == caught
    return cuts


def board(out, title, inputs):
    page = Image.new("RGB", (1216, 922), INK)
    pen = ImageDraw.Draw(page)
    pen.text((14, 14), "№80    /    "+title, font=TITLE, fill=PAPER)
    pen.text((1202, 26), "Blender Cycles   ·   Модели и постановка из C++   ·   Вне UE",
             anchor="rm", font=ACTOR, fill=DIM)
    for i, (root, t, label) in enumerate(inputs):
        path = root / f"t{t:.2f}.jpg"
        x, y = 6+604*(i % 2), 54+288*(i//2)
        with Image.open(path) as img:
            lum = img.convert("L")
            assert img.size == (600, 250) and lum.getextrema()[1] > 60
            assert 10 < ImageStat.Stat(lum).mean[0] < 242, path
            page.paste(img, (x, y))
        assert pen.textlength(label, font=ACTOR) < 585
        pen.text((x+8, y+258), label, font=ACTOR, fill=MINT if i % 2 else PAPER)
    page.save(out, quality=84, optimize=True)


def run(root, out, first=None):
    assert set.union(*(read(root, plan) for plan in range(1, 13))) == set(range(731, 748))
    board(out / "Reel.jpg", "Место номер два", [
        (root, 1.74, "Царёв    /    «Он мне первое всегда брал.»"),
        (root, 7.66, "Второй билет на премьеру"),
        (root, 10.54, "Под сиденьем    /    Подхватить лоток"),
        (root, 15.78, "Диск Антона"),
        (root, 21.55, "Царёв замечает склейку"),
        (root, 25.39, "Областная сводка    /    22:14")])
    board(out / "Choices.jpg", "След Антона", [
        (root, 17.95, "Утюг забирает диск"),
        (root, 18.13, "По корешку вдвоём проходят в аппаратную"),
        (root, 24.54, "Приказ на экране    /    0,8 секунды на снимок"),
        (root, 31.12, "Опоздал    /    «Только сводка. Приказ мелькнул.»"),
        (root, 33.63, "Целое письмо    /    «Уходите вместе»"),
        (root, 34.11, "На обрывке осталось одно слово")])
    if first:
        for name, title, shots in [
                ("Contact", "Кадрирование", [(7.66, "Билет"), (21.55, "Съёмка"), (33.63, "Записка")]),
                ("Locked", "Одна камера", [(10.54, "Пальцы и лоток"), (15.78, "Хват диска"),
                                            (17.95, "Передача Утюгу")])]:
            pairs = []
            for t, label in shots:
                pairs += [(first, t, "До    /    "+label), (root, t, "После    /    "+label)]
            board(out / (name+".jpg"), title, pairs)


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
