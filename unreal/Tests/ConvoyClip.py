"""Монтаж двух четырёхсекундных фрагментов №47. Звук и события из ConvoyWorld."""
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import ACTOR, AMBER, BODY, CANVAS, DIM, INK, MINT, PAPER, SMALL, TITLE, movie, shot


def caption(root, i, row):
    assert i * 20 == int(row["tick"])
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    radio, stall, rescue = (root/"convoy-spoken.txt").read_text(encoding="utf-8").splitlines()
    if i < 10 and radio:
        who, line, note = "ЗВУКАЧ    /    РАЦИЯ", radio, "Каменная"
    elif i < 10:
        who, line, note = "КАМЕННАЯ", "Фургон глохнет на подъезде к лесоскладу.", "Харовск"
    elif i < 24:
        who, line, note = "ЦАРЁВ    /    В ЧИТЫРКЕ", stall, "Каменная"
    else:
        who, line, note = "УТЮГ    /    У ФУРГОНА", rescue, "За звукачом"
    d.text((14, 249), who, MINT, ACTOR)
    d.text((562, 249), note, AMBER, ACTOR, anchor="ra")
    d.text((14, 281), line, PAPER, BODY)
    footer = "№47   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Голоса ElevenLabs"
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, 355, 576*(i+1)//48, 357), MINT)
    return page


def compare(root):
    page = Image.new("RGB", (1048, 1128), INK)
    d = ImageDraw.Draw(page)
    d.text((16, 14), "47    /    Проверка звука", PAPER, TITLE)
    d.text((1032, 19), "Геометрия P35M   ·   Blender Cycles   ·   Вне UE", DIM, ACTOR, anchor="ra")
    for j, label in enumerate(("Шасси №22   /   Исходная комплектация", "Исходная кабина",
                               "№47   /   Выездной звук БПАН", "Царёв и Утюг едут за фургоном",
                               "Второй микрофон и усилитель", "Акустика и проводка")):
        x, y = 8 + j%2*520, 52 + j//2*358
        with Image.open(root / ("base" if j < 2 else "tour") / f"view{j if j < 2 else j-2}.jpg") as p:
            assert p.size == (800, 492)
            page.paste(p.resize((512, 315), Image.Resampling.LANCZOS), (x, y))
        d.text((x+6, y+323), label, MINT if j >= 2 else DIM, ACTOR)
    page.save(root/"Convoy.jpg", quality=85, optimize=True)


if __name__ == "__main__":
    root = Path(sys.argv[1])
    compare(root)
    with (root/"convoy-cuts.csv").open() as f:
        cues = list(csv.DictReader(f))
    assert cues[192]["hazard_lm"] == "180"
    assert cues[731]["visible"] == "1" and cues[732]["visible"] == "0"
    assert (root/"convoy.s16").stat().st_size == 8*48000*4
    movie(root, cues, root/"Convoy.mp4", seconds=8, audio_name="convoy.s16", draw=caption)
