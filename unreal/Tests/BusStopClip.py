"""№54. Реплики, жесты и шумы из C++, кадры P35H и P35M в Blender вне UE."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 30


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    phases = [(0, 1), (720, 2), (780, 3), (1260, 4), (1380, 5)]
    start = 2100 if plan == 1 else 2544 if plan == 5 else 2240
    if plan != 1:
        phases.append((2100, 6))
    if plan == 5:
        phases.extend(((2160, 7), (2400, 6)))
    phases.extend(((start, 8), (start+960, 9)))
    for tick, row in enumerate(rows):
        assert int(row["tick"]) == tick and None not in row
        anchor, phase = max(pair for pair in phases if pair[0] <= tick)
        assert int(row["phase"]) == phase and 318 <= int(row["cut"]) <= 328
        elapsed = 0. if phase in (2, 4, 9) else (tick-anchor)/HZ
        assert abs(float(row["elapsed"])-elapsed) < .0001
        assert int(row["pick"]) == (0 if tick < 1380 else [1, 2, 3, 3, 2][plan-1])
        assert int(row["paid"]) == (plan >= 3 and tick >= 1380)
        distance = float(row["distance_cm"])
        assert 0 <= distance <= 2562.5 and (tick >= start+222 or distance == 0.)
        if phase == 9:
            assert distance == 2562.5
    return rows


def check_pcm(root, rows):
    pcm = array.array("h", (root/"busstop.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for tick, row in enumerate(rows):
        if int(row["phase"]) in (2, 4, 6, 9):
            assert not any(pcm[tick*800:(tick+1)*800])
    for a, b in ((0, 720), (780, 1260), (1380, 2100), (2240, 3200)):
        assert max(map(abs, pcm[a*800:b*800])) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or "РЕЙС 35"
    note = {1:"У «Рубежа»", 2:"E   Открыть сообщение", 3:"Расписание",
            4:"3   Показать график", 5:"Громкая связь",
            6:"E   Снять номер" if int(row["focus"]) else "Фокусировка",
            8:"Отъезд", 9:"E   Подтвердить"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"] or "Двери закрываются")):
        d.text((14, 272+22*k), line, PAPER, BODY)
    footer = "№54   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(root, output):
    sheet("№54    /    До звонка", [
        (root/"t0.90.jpg", "У остановки в Харовске"),
        (root/"t4.60.jpg", "Царёв решает ждать"),
        (root/"t7.38.jpg", "Объезд и звонок Каспера    /    График"),
        (root/"waiver.jpg", "Без звонка    /    Договор из №49"),
        (root/"t18.50.jpg", "Снимок с регистратора Утюга"),
        (root/"t23.62.jpg", "Рейс уезжает от «Рубежа»")
    ], output/"BusStop.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    dest = Path(sys.argv[2])
    dest.mkdir(parents=True, exist_ok=True)
    routes = [sequence(source, i) for i in range(1, 6)]
    # В интерактивной версии можно выбрать любой путь. В ролике показан звонок.
    main = routes[2]
    check_pcm(source, main)
    compare(source, dest)
    movie(source, main, dest/"BusStop.mp4", seconds=DURATION, audio_name="busstop.s16", draw=caption)
