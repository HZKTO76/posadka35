"""№78. Контроль тактов C++, реплик и рендеров Blender."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageStat
from DuetClip import HZ, ACTOR, TITLE, INK, PAPER, MINT, DIM


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 37*HZ
    call = "ЗВУКАЧ" if plan >= 5 else "ДЮША"
    cast = ["ЦАРЁВ", "УТЮГ", "ЦАРЁВ", "", "УТЮГ", "ЦАРЁВ", call, "", "АНТОН",
            call, "АНТОН" if plan in (1, 5, 6) else "ДЮША", "УТЮГ", "ЦАРЁВ", "УТЮГ", ""]
    cuts = set()
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        assert int(row["recorded"]) == plan % 2
        assert int(row["engineer"]) == (plan >= 5)
        caught = plan % 2 and tick > 2088
        assert int(row["caught"]) == caught
        assert float(row["window"]) == (2052 <= tick < 2136 and not caught)
        assert int(row["pick"]) == ((plan+1)//2 if tick >= 1200 else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        assert cast[cut-699] == row["speaker"] and bool(row["speaker"]) == bool(row["line"])
    assert (707 in cuts) == (plan == 1)
    return cuts


def board(out, title, inputs):
    page = Image.new("RGB", (1216, 922), INK)
    pen = ImageDraw.Draw(page)
    pen.text((14, 14), "№78    /    "+title, font=TITLE, fill=PAPER)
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
    assert set.union(*(read(root, plan) for plan in range(1, 7))) == set(range(699, 714))
    board(out / "Spool.jpg", "Последний дубль", [
        (root, 1.60, "Утюг и Царёв в заброшенной студии"),
        (root, 9.22, "Сторона Б или звонок Дюше"),
        (root, 17.53, "Утюг ловит паузу между составами"),
        (root, 20.75, "Антон    /    «Раз, два, три. Стрелка, замри»"),
        (root, 23.19, "Антон    /    «Семь шагов. В седьмой ищи»"),
        (root, 25.95, "Утюг    /    «Два по трубе. Он ещё жив»")])
    board(out / "Choices.jpg", "Другие пути к будке", [
        (root, 11.40, "Утюг    /    «Чистая. Дюша, ты у путей?»"),
        (root, 14.07, "Дюша    /    «У переезда. Дам послушать»"),
        (root, 10.82, "Другая дорога    /    «Помнишь стук для трека Сани?»"),
        (root, 13.97, "Звукач    /    «Левый канал. Там два состава»"),
        (root, 23.58, "Антон    /    «Эй! В седьмой! Я здесь!»"),
        (root, 29.15, "Царёв    /    «За Саню сыграем вместе»")])
    if first:
        for name, title, shots in [
                ("Contact", "Постановка и кадр", [(9.22, "Кассета"), (13.86, "Запасная кассета"),
                                                 (31.63, "Решение Утюга")]),
                ("Locked", "Одна камера", [(1.60, "Студия"), (17.53, "Клавиша метки"),
                                          (23.19, "Царёв вслушивается")])]:
            pairs = []
            for t, label in shots:
                pairs += [(first, t, "До    /    "+label), (root, t, "После    /    "+label)]
            board(out / (name+".jpg"), title, pairs)


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
