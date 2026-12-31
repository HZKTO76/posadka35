"""№57. Внешнее превью из экспортированных P35H/P35M, монтажных планов и шумов C++."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER,
                      SMALL, STEP, WIDTH, lines, movie, sheet, shot)

DURATION = 38


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    phases = [(0, 1), (720, 2), (780, 3), (1020, 4)]
    delay = 1140 if plan in (3, 4) else 0
    if delay:
        failed = 1740 if plan == 3 else 1380
        phases.extend([(failed, 5), (failed+480, 2), (failed+540, 3), (failed+780, 4)])
    if plan != 4:
        phases.append((1380, 4))
    if plan == 4:
        phases.append((2520, 4))
    wait = plan in (1, 4)
    phases.extend([(1740+delay, 6), (2460+delay, 7), (2520+delay, 8 if wait else 9), (3240+delay, 10)])
    strikes = []
    for tick, row in enumerate(rows):
        assert int(row["tick"]) == tick and None not in row
        anchor, phase = max(pair for pair in phases if pair[0] <= tick)
        assert int(row["phase"]) == phase and 352 <= int(row["cut"]) <= 360
        elapsed = (tick-anchor)/HZ if phase not in (2, 7, 10) else 0.
        assert abs(float(row["elapsed"])-elapsed) < .0001 and row["line"].strip()
        assert int(row["pick"]) == (0 if phase < 8 else 1 if wait else 2)
        if int(row["serial"]) > len(strikes):
            strikes.append(int(row["last"]) if int(row["good"]) else -1)
        assert int(row["serial"]) == len(strikes)
        assert (row["line"] == "Шото слышно?") == (phase == 5 and elapsed < 2.)
        if int(row["focus"]):
            centre = .375 + .75*int(row["hits"])
            assert phase == 4 and abs(elapsed-centre) <= (.28001 if int(row["misses"]) else .20001)
    correct = list(range(8))
    assert strikes == (correct[:6]+[-1]+correct[4:] if plan == 3 else
                       [0, 1, -1]+correct if plan == 4 else correct)
    return rows


def check_pcm(root, rows):
    pcm = array.array("h", (root/"eight.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for tick, row in enumerate(rows):
        if int(row["phase"]) in (2, 7, 10):
            assert not any(pcm[tick*800:(tick+1)*800])
        if tick and row["serial"] != rows[tick-1]["serial"]:
            assert max(map(abs, pcm[tick*800:(tick+10)*800])) > 400
    for a, b in ((0, 720), (780, 1740), (1740, 2220), (2280, 2880), (2880, 3600), (3660, 4380)):
        assert max(map(abs, pcm[a*800:b*800])) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or "РУБЕЖ"
    total = 4*int(row["bar"]) + int(row["hits"])
    cue = "E   Удар" if int(row["focus"]) else "Счёт"
    if phase == 4 and row["line"] == "Сирена заглушила стук.":
        cue = "Сбой"
    note = {1:"Царёв   /   Банк", 2:"E   Приготовиться", 3:"Вторая попытка" if int(row["misses"]) else "Темп",
            4:f"{cue}    {total} / 8", 5:"Сбой", 6:"У выхода",
            7:"1   Ждать     2   Уехать", 8:"Ждём Антона", 9:"Уехать вдвоём", 10:"E   Подтвердить"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    footer = "№57   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(root, output):
    sheet("№57    /    Ровно восемь", [
        (root/"t2.51.jpg", "Царёв    /    Сирена глушит голос"),
        (root/"t6.25.jpg", "Связь с Утюгом    /    До счёта"),
        (root/"t12.70.jpg", "Вторая четвёрка    /    Шесть долей"),
        (root/"t15.31.jpg", "Сбой    /    «Шото слышно?»"),
        (root/"t24.98.jpg", "Повтор с пятой    /    Восемь из восьми"),
        (root/"t37.00.jpg", "Царёв    /    Без Антона")
    ], output/"Eight.jpg")


if __name__ == "__main__":
    source, dest = map(Path, sys.argv[1:])
    dest.mkdir(parents=True, exist_ok=True)
    routes = [sequence(source, i) for i in range(1, 5)]
    assert {int(r["cut"]) for route in routes for r in route} == set(range(352, 361))
    main = routes[2]
    check_pcm(source, main)
    compare(source, dest)
    movie(source, main, dest/"Eight.mp4", seconds=DURATION, audio_name="eight.s16", draw=caption)
