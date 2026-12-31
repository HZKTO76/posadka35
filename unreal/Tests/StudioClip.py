"""№51. Экспорт из проекта, без имитации интерфейса и кадров Unreal."""
import array
import bisect
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 43
START = [0, 960, 1020, 1500, 1620, 2100, 2160, 2401, 3361, 3480, 4440]
PHASE = [1, 2, 3, 2, 3, 2, 4, 6, 7, 8, 9]


def sequence(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    prev = (0., 0.)
    for tick, row in enumerate(rows):
        k = bisect.bisect_right(START, tick)-1
        phase = PHASE[k]
        assert int(row["phase"]) == phase and int(row["tick"]) == tick
        assert 288 <= int(row["cut"]) <= 303
        # Переключение канала не запускает аудио и не прибавляет кадр.
        elapsed = (tick-START[k]-int(1560 <= tick < 1620))/HZ
        assert abs(elapsed-float(row["elapsed"])) < .001
        assert int(row["pick"]) == (plan if tick >= 3480 else 0)
        assert int(row["friend"]) == int(tick >= 1560)
        assert int(row["heard"]) == int(tick >= 1500) + 2*int(tick >= 2100)
        current = (float(row["left"]), float(row["right"]))
        assert all(0. <= x <= 1. and abs(x-y)*HZ < 2.76 for x, y in zip(current, prev))
        if phase == 3:
            assert current[1-int(row["friend"])] == 0.
        elif phase == 6:
            assert current[0] == current[1]
        else:
            assert current == (0., 0.)
        prev = current
        assert row["line"].strip() and None not in row
    return rows


def check_pcm(root):
    pcm = array.array("h", (root/"studio.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for a, b in ((960, 1020), (1500, 1620), (2100, 2160), (3361, 3480), (4920, 5160)):
        assert not any(pcm[a*800:b*800])
    for a, b in ((0, 960), (1020, 1500), (1620, 2100), (2160, 2401), (2401, 3361),
                 (3480, 4440), (4440, 4920)):
        assert max(map(abs, pcm[a*800:b*800])) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    speaker = row["speaker"] or {2:"ПУЛЬТ", 3:"СОЛО", 4:"СВЕДЕНИЕ", 6:"МЕШАП",
                                 7:"ТИТРЫ", 9:"ИТОГ"}[phase]
    desk = ("1   Свести по сигналу" if int(row["heard"]) == 3 else
            "Tab   Передать наушники" if int(row["heard"]) and not int(row["friend"]) else
            "E   Включить канал")
    t = float(row["elapsed"])
    note = {1:"Радиорубка ДК    /    Харовск", 2:desk,
            3:"02   БПАН" if int(row["friend"]) else "01   Царёв",
            4:"E   Вместе", 6:"Входящий звонок" if t >= 4. else "01 + 02",
            7:"3   Извиниться в эфире", 8:"В прямом эфире", 9:"E   Подтвердить" if t >= 4. else "Условие Виктории"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    if phase == 4:
        d.rectangle((15, 312, 561, 316), DIM)
        d.rectangle((335, 309, 423, 319), MINT)
        x = 15+round(182*t)
        d.rectangle((x-2, 306, x+2, 322), PAPER)
    footer = "№51   ·   Blender Cycles вне UE   ·   r02.mp3 и шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(source, output):
    sheet("№51   /   Доля за работу", [
        (source/"solo29.75.jpg", "Царёв оставляет только своё имя"),
        (source/"t29.75.jpg", "Царёв извиняется в эфире"),
        (source/"solo31.75.jpg", "Утюг снимает канал гаража"),
        (source/"t31.75.jpg", "Утюг отвечает другу"),
        (source/"solo33.50.jpg", "В титрах остаётся одно имя"),
        (source/"t33.50.jpg", "Двор услышит обе дорожки"),
    ], output/"Studio.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else source
    solo = sequence(source, 2)
    rows = sequence(source, 3)
    assert all(a["cut"] == b["cut"] for a, b in zip(solo, rows))
    assert solo[:3480] == rows[:3480]
    check_pcm(source)
    compare(source, output)
    movie(source, rows, output/"Studio.mp4", seconds=DURATION, audio_name="studio.s16", draw=caption)
