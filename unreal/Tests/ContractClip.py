"""№49. Вне UE. Эпизод через C++ и Blender Cycles с игровыми шумами."""
import array
import bisect
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 41
START = [0, 720, 780, 1260, 1320, 1800, 1860, 2340, 2400, 2880, 3360, 3420, 4620]
PHASE = [1, 2, 3, 2, 4, 2, 5, 2, 6, 8, 9, 10, 11]


def sequence(root):
    with (root/"contract-cuts.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ * DURATION
    for tick, row in enumerate(rows):
        index = bisect.bisect_right(START, tick)-1
        assert int(row["phase"]) == PHASE[index]
        assert int(row["tick"]) == tick and 256 <= int(row["cut"]) <= 271
        assert abs((tick-START[index])/HZ-float(row["elapsed"])) < .001
        assert int(row["pick"]) == (3 if tick >= 3420 else 0)
        assert int(row["stamp"]) == (tick >= 2700)
        assert int(row["window"]) == (2598 <= tick <= 2640)
        assert int(row["pair"]) == (tick >= 3660)
        assert row["line"].strip() and None not in row
    assert float(rows[2700]["press_z"]) == 96.08
    assert float(rows[2700]["paper_x"]) == 82
    pcm = array.array("h", (root/"contract.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    for i, t in enumerate(START):
        if PHASE[i] in (2, 9):
            assert not any(pcm[t*800:START[i+1]*800])
    for tick in (2700, 3960, 4200):
        assert max(map(abs, pcm[tick*800:(tick+24)*800])) > 500
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    elapsed = float(row["elapsed"])
    speaker = row["speaker"] or ("ВЫБОР" if phase in (2, 9) else "ПЕЧАТЬ" if phase == 6 else "ИТОГ")
    note = {1:"Харовск   /   Бокс Антона", 2:"1   Договор      2   Футляр      3   Запись",
            3:"Штраф за простой", 4:"Диск Царёва", 5:"С летней эстрады",
            6:"Лист подан" if elapsed > 2 else "E   СЕЙЧАС" if row["window"] == "1" else "E   В зелёной зоне",
            8:"Печать Антона", 9:"3   Две строки", 10:"Обещание со сцены",
            11:"E   К делу" if elapsed >= 2 else "Два напарника"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    if phase == 6:
        def x(sec):
            return 14+round(547*sec/4)
        d.rectangle((14, 316, 561, 321), "#314350")
        d.rectangle((x(1.65), 315, x(2.2), 322), MINT)
        p = x(min(elapsed, 2))
        d.rectangle((p-1, 312, p+1, 325), PAPER)
    footer = "№49   ·   Blender Cycles вне UE   ·   Шумы из C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def compare(source, output):
    sheet("№49   /   Без копии", [
        (source/"solo22.50.jpg", "Промах. Штамп опускается на стол"),
        (source/"t25.00.jpg", "Утюг успел подложить второй лист"),
        (source/"solo31.50.jpg", "Утюг решает за двоих"),
        (source/"t31.50.jpg", "После записи Утюг зовёт друга к столу"),
        (source/"t33.50.jpg", "Сначала подписывается Утюг"),
        (source/"t35.50.jpg", "Царёв ставит свою подпись рядом"),
    ], output/"Contract.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else source
    rows = sequence(source)
    compare(source, output)
    movie(source, rows, output/"Contract.mp4", seconds=DURATION, audio_name="contract.s16", draw=caption)
