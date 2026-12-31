"""№56. Внешнее превью из экспортированных P35H/P35M, монтажных планов и шумов C++."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER,
                      SMALL, STEP, WIDTH, lines, movie, sheet, shot)

DURATION = 32


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    caught = plan in (1, 4)
    delay = 240 if plan == 3 else 0
    phases = [(0, 1), (720, 2), (780, 3), (1260, 4)]
    if delay:
        phases.append((1740, 5))
    phases.extend((t+delay, p) for p, t in enumerate((1740, 1800, 2280, 2340, 2820, 3300), 6))
    for tick, row in enumerate(rows):
        assert int(row["tick"]) == tick and None not in row
        anchor, phase = max(pair for pair in phases if pair[0] <= tick)
        assert int(row["phase"]) == phase and 340 <= int(row["cut"]) <= 351
        elapsed = (tick-anchor)/HZ if phase in (1, 3, 4, 7, 9, 10) else 0.
        assert abs(float(row["elapsed"])-elapsed) < .0001 and row["line"].strip()
        assert int(row["buddy"]) == (plan == 2)
        pick = (1 if tick >= 900 else 0) if caught else (2 if tick >= 979 else 0)
        assert int(row["pick"]) == pick
        assert int(row["focus"]) == (phase == 3 and not pick and .55 <= elapsed <= 1.65)
        assert int(row["priority"]) == (0 if phase < 7 else 1 if plan%2 else 2)
        h = float(row["height_cm"])
        if phase < 3:
            assert h == 228.
        elif phase == 3:
            assert h <= float(rows[tick-1]["height_cm"])
        elif phase == 5:
            assert h >= float(rows[tick-1]["height_cm"])
        else:
            assert h == (170. if plan == 2 else 46. if plan == 3 and phase == 4 else 185.)
        if phase in (7, 9):
            assert int(row["cut"]) == (347 if (phase == 7) == (plan%2 == 0) else 346)
    return rows


def check_pcm(root, rows):
    pcm = array.array("h", (root/"brace.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for tick, row in enumerate(rows):
        if int(row["phase"]) in (2, 6, 8, 11):
            assert not any(pcm[tick*800:(tick+1)*800])
    for a, b in ((0, 720), (780, 1260), (1260, 1740), (1800, 2280), (2340, 2820), (2820, 3300)):
        assert max(map(abs, pcm[a*800:b*800])) > 400
    # В первом варианте нижний профиль останавливается на высоте 185 см.
    assert max(map(abs, pcm[8900*96:8925*96])) > 6000


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or "РУБЕЖ"
    cue = "Захват" if int(row["pick"]) else "E   Подхватить" if int(row["focus"]) else "Жди сигнала"
    note = {1:"Утюг   /   Лестница", 2:"E   Приготовиться", 3:cue,
            4:"Утюг   /   Удержание", 6:"1   Кассир    2   Старик", 7:"Взгляд кассира",
            8:"E   Позвать старика", 9:"Взгляд старика", 10:"У двери", 11:"E   Подтвердить"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    footer = "№56   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(root, output):
    sheet("№56    /    Держи дверь", [
        (root/"t1.00.jpg", "Утюг слышит мотор    /    Царёв замечает людей"),
        (root/"t9.70.jpg", "Успел    /    Ручки на высоте 184 см"),
        (root/"t10.95.jpg", "Помощь после показа    /    Бпанчик держит край"),
        (root/"t14.90.jpg", "Без помощи    /    Утюг поднимает створку с пола"),
        (root/"t17.20.jpg", "Кассир идёт первой    /    Застрял каблук"),
        (root/"t21.40.jpg", "Старик пригибается    /    Взгляд из-под створки")
    ], output/"Brace.jpg")


if __name__ == "__main__":
    source, dest = map(Path, sys.argv[1:])
    dest.mkdir(parents=True, exist_ok=True)
    routes = [sequence(source, i) for i in range(1, 5)]
    assert {int(r["cut"]) for route in routes for r in route} == set(range(340, 352))
    main = routes[0]
    check_pcm(source, main)
    compare(source, dest)
    movie(source, main, dest/"Brace.mp4", seconds=DURATION, audio_name="brace.s16", draw=caption)
