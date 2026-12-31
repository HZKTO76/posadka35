"""№52. Ветвление на верстаке. Геометрия игры, монтаж вне UE."""
import array
import bisect
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 37
INTRO = [(0, 1), (720, 2), (780, 3), (1260, 2), (1320, 3), (1800, 4)]
AIR = [(1920, 5), (2040, 6), (2520, 5), (2640, 6), (3120, 7), (3840, 9)]
DEBT = [(1920, 8), (2640, 9)]


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    start, phases = zip(*(INTRO + (AIR if plan == 3 else DEBT)))
    for tick, row in enumerate(rows):
        k = bisect.bisect_right(start, tick)-1
        phase = phases[k]
        assert int(row["phase"]) == phase and int(row["tick"]) == tick
        assert 304 <= int(row["cut"]) <= 317
        elapsed = 0. if phase in (2, 4, 5) else (tick-start[k])/HZ
        assert abs(elapsed-float(row["elapsed"])) < .001
        assert int(row["pick"]) == (plan if tick >= 1920 else 0)
        assert int(row["item"]) == 1 + int(tick >= 1260)
        assert int(row["seen"]) == int(tick >= 1260) + 2*int(tick >= 1800)
        gain = 2 + int(plan == 3 and 1980 <= tick < 2580)
        need = 1 if plan == 2 else 2
        assert int(row["gain"]) == gain and int(row["peak"]) == -6+8*(gain-need)
        assert row["line"].strip() and None not in row
    return rows


def check_pcm(root):
    pcm = array.array("h", (root/"advance.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for a, b in ((720, 780), (1260, 1320), (1800, 2040), (2520, 2640), (4320, 4440)):
        assert not any(pcm[a*800:b*800])
    for a, b in ((0, 720), (780, 1260), (1320, 1800), (2040, 2520), (2640, 3120),
                 (3120, 3840), (3840, 4320)):
        assert max(map(abs, pcm[a*800:b*800])) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or {2:"ВЕРСТАК", 4:"АВАНС", 5:"ВХОД", 6:"ПРОБА", 7:"В ЭФИРЕ", 9:"ИТОГ"}[phase]
    t = float(row["elapsed"])
    peak = int(row["peak"])
    note = {1:"Гараж БПАН    /    Харовск", 2:"E   Осмотреть",
            3:"01   Сабвуфер" if int(row["item"]) == 1 else "02   Инструмент",
            4:"3   Собрать в эфире", 5:f"Вход {row['gain']}    /    {peak:+} дБ",
            6:"Перегруз" if peak > 0 else "Уровень в норме",
            7:"Заявки слушателей", 9:"E   Подтвердить" if t >= 4. else "Ответ Виктории"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    if phase in (5, 6):
        for j in range(26):
            db = j-22
            colour = MINT if db <= -4 else AMBER if db < 0 else "#fa735d"
            d.rectangle((15+21*j, 309, 31+21*j, 318), colour if db <= peak else "#31424a")
    footer = "№52   ·   Blender Cycles вне UE   ·   r02.mp3 и шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(source, output):
    sheet("№52   /   Шумовой порог", [
        (source/"t7.50.jpg", "Сабвуфер Царёва"),
        (source/"t12.25.jpg", "Инструмент Утюга"),
        (source/"p1-23.25.jpg", "1   Сабвуфер продан"),
        (source/"p2-23.25.jpg", "2   Ящик в залоге"),
        (source/"t26.75.jpg", "3   Сбор по заявкам слушателей"),
        (source/"t33.25.jpg", "После эфира обе вещи на месте"),
    ], output/"Advance.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else source
    sale, pawn, rows = (sequence(source, i) for i in (1, 2, 3))
    assert all(a["cut"] == b["cut"] for a, b in zip(sale, pawn))
    for i in range(4*HZ):
        assert sale[2640+i]["cut"] == rows[3840+i]["cut"]
    check_pcm(source)
    compare(source, output)
    movie(source, rows, output/"Advance.mp4", seconds=DURATION, audio_name="advance.s16", draw=caption)
