"""№48. Сборка просмотра из выгрузки C++ и кадров Blender Cycles, вне UE."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL, STEP,
                      WIDTH, lines, movie, sheet, shot)

DURATION = 36
STARTS = {1: 0, 2: 720, 3: 780, 4: 1260, 5: 1500, 7: 2220, 8: 3180, 9: 3960}


def sequence(root):
    with (root/"openair-cuts.csv").open(encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        assert int(row["tick"]) == tick and 240 <= int(row["cut"]) <= 251
        assert phase == max(p for p, start in STARTS.items() if start <= tick)
        offset = tick-STARTS[phase]
        assert abs(offset/HZ-float(row["elapsed"])) < .001
        assert int(row["choice"]) == (2 if phase >= 3 else 0)
        assert int(row["deal"]) == int(phase == 9)
        assert row["line"].strip() and None not in row
        hits = sum(tick > t for t in (1620, 1860, 2100))
        assert int(row["hits"]) == hits
        assert int(row["lit"]) == int(phase == 5 and hits < 3 and offset >= HZ*(2*hits+1)-24)
        if phase == 7:
            assert row["speaker"] == ("ЦАРЁВ", "УТЮГ")[(offset//(2*HZ))%2]
    pcm = array.array("h", (root/"openair.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    # A delivered review line plays for up to two seconds after the deal.
    assert not any(pcm[720*800:780*800]) and not any(pcm[(3960+2*HZ)*800:])
    for tick in (1620, 1860, 2100):
        assert max(map(abs, pcm[tick*800:(tick+12)*800])) > 1000
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    elapsed = float(row["elapsed"])
    hits = int(row["hits"])
    speaker = row["speaker"] or {2:"ВЫБОР", 3:"СЦЕНА", 5:"РИТМ", 8:"ВЫБОР", 9:"ИТОГ"}[phase]
    note = {1:"Харовск   /   Летняя эстрада", 2:"1   Стук       2   Пятак", 3:"Проверка звука",
            4:"E   Три сигнала", 5:"Вступили!" if hits == 3 else
            f"{hits+1} / 3      E   " + ("СЕЙЧАС" if row["lit"] == "1" else "В жёлтой зоне"),
            7:"«Сдача»   /   Без фонограммы", 8:"Предложение Антона" if elapsed < 6 else
            "1   Назвать обоих       2   За кулисами", 9:"К Антону" if elapsed >= 2 else "Микрофон включён"}[phase]
    assert ACTOR.getlength(speaker+note) < WIDTH-44
    d.text((14, HEIGHT+9), speaker, MINT, ACTOR)
    d.text((562, HEIGHT+9), note, AMBER, ACTOR, anchor="ra")
    for k, line in enumerate(lines(row["line"])):
        d.text((14, 272+22*k), line, PAPER, BODY)
    if phase == 5:
        def x(sec):
            return 14+round(547*sec/6)
        d.rectangle((14, 316, 561, 321), "#314350")
        for k in range(3):
            d.rectangle((x(.8+2*k), 315, x(1.3+2*k), 322), MINT if k < hits else AMBER)
        d.rectangle((x(elapsed)-1, 312, x(elapsed)+1, 325), PAPER)
    footer = "№48   ·   Blender Cycles вне UE   ·   r02.mp3 и шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else source
    rows = sequence(source)
    sheet("№48   /   Сорванный куплет", [
        (source/"t1.00.jpg", "Вернулись за звукачом. Два микрофона"),
        (source/"solo1.00.jpg", "Финишировали одни. Утюг уступил микрофон"),
        (source/"t13.50.jpg", "На третий звон нужно вступить вместе"),
        (source/"solo13.50.jpg", "Без пятака Утюг задаёт ритм хлопками"),
        (source/"t25.50.jpg", "Утюг заканчивает строчку друга"),
        (source/"solo21.50.jpg", "С одним микрофоном отвечает зал"),
    ], output/"OpenAir.jpg")
    movie(source, rows, output/"OpenAir.mp4", seconds=DURATION, audio_name="openair.s16", draw=caption)
