"""№50. Кадры Blender Cycles по данным C++, обзорный монтаж вне UE."""
import array
import bisect
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 40
START = [0, 960, 1440, 1560, 2040, 2220, 3180, 3240, 4200]
PHASE = [1, 2, 3, 4, 3, 5, 6, 7, 8]


def sequence(root, name, plan):
    with (root/name).open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    prev = 2.
    for tick, row in enumerate(rows):
        k = bisect.bisect_right(START, tick)-1
        phase = PHASE[k]
        assert int(row["phase"]) == phase and int(row["tick"]) == tick
        assert 272 <= int(row["cut"]) <= 287
        assert abs((tick-START[k])/HZ-float(row["elapsed"])) < .001
        assert int(row["pick"]) == (plan if tick >= 3240 else 0)
        assert int(row["number"]) == (71 if plan == 3 else 35)
        target = (3 if plan == 3 else 1) if tick >= 2100 else 2
        assert int(row["row"]) == target
        current = float(row["ruler"])
        assert abs(prev-current) < .08 and 1 <= current <= 3
        if tick < 2100 or tick >= 2120:
            assert current == target
        else:
            assert abs(current-target) <= abs(prev-target)
        prev = current
        assert row["line"].strip() and None not in row
    return rows


def check_pcm(root):
    pcm = array.array("h", (root/"window.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for a, b in ((1440, 1560), (2040, 2100), (2120, 2220), (3180, 3240)):
        assert not any(pcm[a*800:b*800])
    for a, b in ((0, 960), (960, 1440), (2100, 2120), (2220, 3180), (3240, 4200), (4200, 4680)):
        assert max(map(abs, pcm[a*800:b*800])) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or {3:"ВЕДОМОСТЬ", 6:"ВЫБОР", 8:"ИТОГ"}[phase]
    row_id = (14, 35, 48, 71)[int(row["row"])]
    note = {1:"Базарная    /    Кафе напротив банка", 2:"Корешок ДК 71    ·    35 000",
            3:f"1   Выше    2   Ниже    3   Корешок    E   Сверить {row_id}",
            4:"Сумма та же. Номер чужой.", 5:"ДК 71    ·    3 500 000", 6:"3   Предложить эфир",
            7:"Прямой эфир БПАН", 8:"E   В ДК" if float(row["elapsed"]) >= 4. else "Банк «Рубеж»"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    footer = "№50   ·   Blender Cycles вне UE   ·   Шумы из C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(source, output):
    sheet("№50   /   Рубеж", [
        (source/"other3.00.jpg", "Утюг подписал за двоих. Царёв видит лист впервые"),
        (source/"t3.00.jpg", "Царёв назвал обоих в эфире. Подписали вместе"),
        (source/"other9.00.jpg", "Корешок №35. Гонорар за концерт БПАН"),
        (source/"t9.00.jpg", "Корешок №71. Гонорар тот же"),
        (source/"other19.50.jpg", "Утюг один в договоре. Строка №35"),
        (source/"t19.50.jpg", "В договоре оба. Строка №71"),
    ], output/"Window.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else source
    sequence(source, "second-cuts.csv", 2)
    rows = sequence(source, "window-cuts.csv", 3)
    check_pcm(source)
    compare(source, output)
    movie(source, rows, output/"Window.mp4", seconds=DURATION, audio_name="window.s16", draw=caption)
