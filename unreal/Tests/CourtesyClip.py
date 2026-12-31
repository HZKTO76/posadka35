"""№55. Внешнее превью из экспортированных P35H/P35M, монтажных планов и шумов C++."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER,
                      SMALL, STEP, WIDTH, lines, movie, sheet, shot)

DURATION = 30


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    phases = [(0, 1), (720, 2), (1200, 3), (1260, 4), (1740, 5)]
    if plan != 2:
        phases.append((1800, 6))
    if plan >= 3:
        phases.extend(((1860, 7), (2100, 6)))
    if plan == 4:
        phases.append((2160, 5))
    start = (1944, 1800, 2244, 2220)[plan-1]
    help_guard = plan in (1, 3)
    phases.extend(((start, 8 if help_guard else 9), (start+960, 10)))
    for tick, row in enumerate(rows):
        assert int(row["tick"]) == tick and None not in row
        anchor, phase = max(pair for pair in phases if pair[0] <= tick)
        assert int(row["phase"]) == phase and 329 <= int(row["cut"]) <= 339
        elapsed = (tick-anchor)/HZ
        if phase in (3, 10):
            elapsed = 0.
        if phase == 5:
            elapsed = min(.5, elapsed)
        assert abs(float(row["elapsed"])-elapsed) < .0001
        assert int(row["whole"]) == (plan in (1, 3))
        assert int(row["pick"]) == (0 if phase < 6 else 1 if phase < 8 or help_guard else 2)
        assert int(row["misses"]) == (plan >= 3 and 1860 <= tick < start)
        assert int(row["focus"]) == (phase == 6 and elapsed >= .8)
        power = float(row["light_lm"])
        assert 0 <= power <= 1060. and row["line"].strip()
        if phase == 1:
            assert power == 1060.
        if phase >= 3 or (phase == 2 and elapsed >= .38):
            assert power == 0.
        if tick:
            assert power <= float(rows[tick-1]["light_lm"])
    return rows


def check_pcm(root, rows):
    pcm = array.array("h", (root/"courtesy.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for tick, row in enumerate(rows):
        if int(row["phase"]) in (3, 5, 6, 10):
            assert not any(pcm[tick*800:(tick+1)*800])
    for a, b in ((0, 720), (720, 1200), (1260, 1740), (1944, 2904)):
        assert max(map(abs, pcm[a*800:b*800])) > 400
    # Хлопок и падение соответствуют началу движения камеры сторожа.
    assert max(map(abs, pcm[6680*96:6740*96])) > 8000


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or "РУБЕЖ"
    note = {1:"Царёв   /   Вход", 2:"Лестница", 3:"Tab   Перейти к Утюгу",
            4:"Утюг   /   У ступеней", 5:"1   Помочь сторожу",
            6:"E   Поднять" if int(row["focus"]) else "Дождись руки",
            8:"Утюг   /   Подъём", 10:"E   Подтвердить"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    footer = "№55   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(root, output):
    sheet("№55    /    Вежливые люди", [
        (root/"t6.00.jpg", "06,00 с     /     До отключения света"),
        (root/"t6.58.jpg", "06,58 с     /     То же положение камеры"),
        (root/"t12.00.jpg", "На лестнице    /    Взгляд сторожа"),
        (root/"t16.25.jpg", "Захват    /    Утюг подхватывает сторожа"),
        (root/"t26.00.jpg", "Помогли    /    Сторож встал"),
        (root/"leave.jpg", "Прошли мимо    /    Взгляд со ступеней")
    ], output/"Courtesy.jpg")


if __name__ == "__main__":
    source, dest = map(Path, sys.argv[1:])
    dest.mkdir(parents=True, exist_ok=True)
    routes = [sequence(source, i) for i in range(1, 5)]
    assert {int(r["cut"]) for route in routes for r in route} == set(range(329, 340))
    main = routes[0]
    check_pcm(source, main)
    compare(source, dest)
    movie(source, main, dest/"Courtesy.mp4", seconds=DURATION, audio_name="courtesy.s16", draw=caption)
