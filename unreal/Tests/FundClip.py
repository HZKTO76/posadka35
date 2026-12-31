"""№59. Три расчёта общака и короткий ролик после сбора на стадионе.

FundClip.py ПАПКА_ЭКСПОРТА [ПАПКА_ВЫДАЧИ] [--sheet]
Для планов 1 и 2 нужны p1-28.00.jpg и p2-28.00.jpg после --times 28.
План 3 рендерить последним, включая выгрузку fund.s16 и frames.
Для одного листа хватит --times 9 15 28 30.5 вместо --sequence.
"""
import argparse
import array
import bisect
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, FPS, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      STEP, WIDTH, lines, movie, sheet, shot)

DURATION = 33
START = (0, 864, 960, 1536, 1680, 2256, 2400, 3264, 3840)
PHASE = (1, 2, 3, 2, 3, 4, 5, 6, 6)
ROLES = (("РОМА", "ЦАРЁВ", "УТЮГ"), (), ("ЦАРЁВ", "УТЮГ"), (), ("УТЮГ", "ЦАРЁВ"), (),
         ("ЦАРЁВ", "УТЮГ", "ЦАРЁВ"), ("УТЮГ", "ЦАРЁВ"), ())
CUTS = ((361, 362, 363), (364,), (365, 363), (364,), (366, 362), (367,),
        (368, 369, 362), (370, 371), (371,))


def sequence(source, plan):
    with (source/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    # В плане 2 Царёв оставил Антона, поэтому недостача есть до покупки клуба.
    before = int(rows[0]["amount"])
    assert 1_900_000 <= before <= 2_100_000
    for tick, row in enumerate(rows):
        k = bisect.bisect_right(START, tick)-1
        part = (tick-START[k])//288 if ROLES[k] else 0
        elapsed = (tick-START[k])/HZ if ROLES[k] else 4.8 if k == 8 else 0.
        assert int(row["tick"]) == tick and int(row["phase"]) == PHASE[k]
        assert int(row["cut"]) == CUTS[k][part] and abs(float(row["elapsed"])-elapsed) < .001
        assert int(row["item"]) == 1+int(tick >= 1536)
        assert int(row["seen"]) == int(tick >= 1536)+2*int(tick >= 2256)
        pick = plan if tick >= 2400 else 0
        assert int(row["pick"]) == pick and int(row["rally"]) == int(plan == 3)
        assert int(row["amount"]) == before-(0, 0, 600_000, 150_000)[pick]
        assert row["speaker"] == (ROLES[k][part] if ROLES[k] else "")
        assert None not in row and bool(row["line"].strip()) == bool(ROLES[k])
    for line in {r["line"] for r in rows}:
        lines(line)
    return rows


def check_audio(source):
    pcm = array.array("h", (source/"fund.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    for i, (start, end) in enumerate(zip(START, (*START[1:], DURATION*HZ))):
        samples = pcm[start*800:end*800]
        if ROLES[i]:
            assert max(map(abs, samples)) > 400
        else:
            assert not any(samples)


def balance(row):
    return f'{int(row["amount"]):,} $'.replace(",", " ")


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, item = int(row["phase"]), int(row["item"])
    label = row["speaker"] or {2: "ВЕРСТАК", 4: "ВЫБОР", 6: "ОБЩАК"}[phase]
    detail = {1: "Гараж БПАН    /    Харовск", 2: "E    Осмотреть",
              3: "01    Касса" if item == 1 else "02    Ключ клуба",
              4: "3    Сбор на стадионе состоялся", 5: "Вместе с БПАН",
              6: "Остаток    /    " + balance(row)}[phase]
    text = row["line"]
    if not text:
        text = {2: "Проверить выручку" if item == 1 else "Прочитать смету",
                4: "1   Запас        2   Купить клуб        3   Скинуться",
                6: "E   Подтвердить        1   Передумать"}[phase]
    assert ACTOR.getlength(label+detail) < WIDTH-44
    d.text((14, HEIGHT+9), label, MINT, ACTOR)
    d.text((562, HEIGHT+9), detail, AMBER, ACTOR, anchor="ra")
    parts = lines(text)
    for k, line in enumerate(parts):
        d.text((14, (270 if len(parts) > 1 else 280)+22*k), line, PAPER, BODY)
    footer = "№59    ·    Blender Cycles вне UE    ·    Шумы из C++    ·    Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(source, output, plans):
    def still(t):
        path = source/f"frames/{round(t*FPS):04}.jpg"
        return path if path.exists() else source/f"t{t:.2f}.jpg"
    a, b, c = (balance(rows[-1]) for rows in plans)
    sheet("№59   /   Общак", [
        (still(9), "Царёв пересчитывает выручку"),
        (still(15), "Утюг вспоминает первый куплет"),
        (source/"p1-28.00.jpg", "1   В запасе    /    "+a),
        (source/"p2-28.00.jpg", "2   Клуб без сбора, Антона бросили    /    "+b),
        (still(28), "3   Клуб со сбором БПАН    /    "+c),
        (still(30.5), "«Пиши через плюс. В одну строчку»"),
    ], output/"Fund.jpg")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("output", type=Path, nargs="?")
    cli.add_argument("--sheet", action="store_true", help="Только сравнительный лист")
    args = cli.parse_args()
    dest = args.output or args.source
    dest.mkdir(parents=True, exist_ok=True)
    takes = [sequence(args.source, i) for i in (1, 2, 3)]
    assert int(takes[0][0]["amount"]) == int(takes[1][0]["amount"])+100_000 == int(takes[2][0]["amount"])
    compare(args.source, dest, takes)
    if not args.sheet:
        check_audio(args.source)
        movie(args.source, takes[2], dest/"Fund.mp4", seconds=DURATION, audio_name="fund.s16", draw=caption)
