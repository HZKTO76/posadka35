"""№79. Контроль тактов C++, реплик и рендеров Blender."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageStat
from DuetClip import HZ, ACTOR, TITLE, INK, PAPER, MINT, DIM


ALL_SHOTS = set(range(715, 731)) | {1791, 1792, 1793, 1794}


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 42*HZ
    called = plan >= 5
    cast = ["ЦАРЁВ", "УТЮГ", "ЦАРЁВ", "", "", "УТЮГ", "ЦАРЁВ", "УТЮГ", "УТЮГ",
            "", "", "УТЮГ" if called else "ЦАРЁВ", "ЦАРЁВ", "УТЮГ", "ЦАРЁВ", ""]
    # Второй и третий планы приходят к корешку по разным часам.
    if plan in (2, 3):
        ticket = 33.12 if plan == 2 else 30.81
        assert int(rows[round(ticket * HZ)]["cut"]) == 727
    cuts = set()
    transfer = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        assert int(row["called"]) == called and int(row["done"]) == (tick >= 1512)
        caught = plan % 2 and tick > 1224
        assert int(row["caught"]) == caught
        assert float(row["window"]) == (1200 <= tick < 1284 and not caught)
        assert int(row["pick"]) == ((plan+1)//2 if called or tick >= 1680 else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        passing = int(row["phase"]) == 6 and 1.0 <= float(row["elapsed"]) < 3.0
        assert (cut == 1794) == passing, (plan, tick, cut)
        if passing:
            transfer.append(tick)
            actor = "УТЮГ" if called else "ЦАРЁВ"
        elif cut in (1791, 1792, 1793):
            assert plan < 3 and int(row["phase"]) in (4, 5)
            actor = "УТЮГ" if int(row["phase"]) == 4 else ""
        else:
            actor = cast[cut-715]
        assert actor == row["speaker"] and bool(row["speaker"]) == bool(row["line"])
        assert (row["line"] != "Два раза, Царь. Прямо в ладонь.") or called
    # Начало After зависит от выхода за врачом и решения до приезда.
    first = (305 if plan <= 2 else 276 if plan <= 4 else 262) * HZ // 10
    assert transfer == list(range(first, first + 2 * HZ))
    assert int(rows[first - 1]["cut"]) == 726 and int(rows[first + 2 * HZ]["cut"]) == 727
    assert cuts & {1791, 1792, 1793} == ({1791, 1792, 1793} if plan < 3 else set())
    assert (719 in cuts) != called and (722 in cuts) == (plan < 3)
    return cuts


def board(out, title, inputs):
    page = Image.new("RGB", (1216, 922), INK)
    pen = ImageDraw.Draw(page)
    pen.text((14, 14), "№79    /    "+title, font=TITLE, fill=PAPER)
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


def run(root, out, first=None, grip=None, face=None):
    assert set.union(*(read(root, plan) for plan in range(1, 7))) == ALL_SHOTS
    board(out / "Halt.jpg", "Ничего не сказал", [
        (root, 1.60, "Будка у переезда    /    Врач уже в пути"),
        (root, 11.88, "Царёв и Утюг поднимают Антона на выдохе"),
        (root, 22.70, "Антон дважды касается руки Утюга"),
        (root, 24.75, "Царёв ждёт ещё одного сигнала"),
        (root, 29.14, "Билет Антона на премьеру клипа"),
        (root, 33.26, "Утюг    /    «Первое он всегда оставлял тебе.»")])
    board(out / "Choices.jpg", "Последние минуты", [
        (root, 18.32, "Царёв    /    «Я за врачом. Не отпускай его.»"),
        (root, 19.55, "Царёв    /    «Он наш куплет просил. Помнишь?»"),
        (root, 20.69, "Утюг    /    «Витя так и не выбил ни слова.»"),
        (root, 21.44, "Утюг    /    «Весь двор на пузе, свет в окне…»"),
        (root, 33.12, "Выскользнул    /    На билете остался обрыв"),
        (root, 30.81, "Вместе на выдохе    /    Целый корешок для №80")])
    for source, name, title, shots in [
            (first, "Contact", "Постановка и кадр", [(7.58, "Царёв"), (22.70, "Ладонь"), (33.26, "Утюг")]),
            (grip, "Locked", "Одна камера", [(11.88, "Плечо"), (22.70, "Пальцы"), (19.95, "Лицо")]),
            (face, "Face", "Утюг    /    Одна камера", [(4.61, "У койки"), (19.95, "Просьба"),
                                                      (26.59, "После сигнала")])]:
        if source:
            pairs = []
            for t, label in shots:
                pairs += [(source, t, "До    /    "+label), (root, t, "После    /    "+label)]
            board(out / (name+".jpg"), title, pairs)


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
