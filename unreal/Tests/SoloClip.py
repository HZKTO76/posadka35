"""№63. Кадры Blender, реплики, монтаж и шумы из SoloExport. Вызывать из SoloReview.sh."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      WIDTH, lines, sheet, shot)
from SuiteClip import FPS, movie

SECONDS = 42
GUIDE = {2: "3    Вернуть деньги и спеть вдвоём", 5: "E              Tab              E",
         10: "E    К Виктории"}
DETAIL = {1: "ДК Харовска", 2: "Решение", 3: "Касса", 4: "Отсчёт",
          5: "Три акцента", 8: "Куплет на двоих", 9: "После выступления", 10: "Запись готова"}


def read(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == SECONDS*HZ
    changes = []
    for i, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or phase != changes[-1][1]:
            changes.append((i, phase))
        assert int(row["tick"]) == i and 421 <= int(row["cut"]) <= 441
        assert int(row["hits"]) == sum(i >= t for t in (2220, 2508, 2796))
        assert int(row["shared"]) == int(plan != 1 and i >= 2508)
        assert int(row["pick"]) == (plan if i >= 960 else 0)
        assert bool(row["line"]) == bool(row["speaker"]) and None not in row
        if row["line"]:
            lines(row["line"])
    assert changes == [(0, 1), (864, 2), (960, 3), (1536, 4), (2112, 5),
                       (2976, 8), (4128, 9), (4992, 10)]
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    d.text((14, HEIGHT+9), row["speaker"] or "ЦАРЁВ", MINT, ACTOR)
    d.text((WIDTH-14, HEIGHT+9), DETAIL[phase], AMBER, ACTOR, anchor="ra")
    cue = row["line"] or GUIDE[phase]
    if phase == 5:
        clock = float(row["elapsed"])
        d.rectangle((18, 300, 558, 302), DIM)
        for j, key in enumerate(("E", "Tab", "E")):
            centre = 18+round((.9+j*2.4)*75)
            hit = j < int(row["hits"])
            d.rectangle((centre-15, 296, centre+15, 306), DIM if hit else MINT)
            d.text((centre, 271), key, DIM if hit else PAPER, BODY, anchor="ma")
        x = 18+round(75*clock)
        d.rectangle((x-2, 291, x+2, 311), AMBER)
    else:
        parts = lines(cue)
        for j, part in enumerate(parts):
            d.text((14, (270 if len(parts) > 1 else 280)+22*j), part, PAPER, BODY)
    d.text((14, 333), "№63   ·   Blender Cycles вне UE   ·   r02.mp3 и шумы C++   ·   Без озвучки", DIM, SMALL)
    d.text((WIDTH-14, 333), f"{i//FPS:02} / {SECONDS} с", DIM, SMALL, anchor="ra")
    return page


def clip(root, dest):
    dest.mkdir(parents=True, exist_ok=True)
    rows = read(root, 3)
    runs = (read(root, 1), read(root, 2), rows)
    pcm = array.array("h", (root/"solo.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == SECONDS*96000 and 400 < max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    with (dest/"solo-cuts.csv").open("w", encoding="utf8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["plan", "seconds", "phase", "cut", "hits", "speaker", "line"])
        for plan, run in enumerate(runs, start=1):
            last = None
            for i, row in enumerate(run):
                now = tuple(row[k] for k in ("phase", "cut", "hits", "speaker", "line"))
                if now != last:
                    writer.writerow((plan, f"{i/HZ:.2f}", *now))
                last = now
    def frame(i):
        return root/f"frames/{i:04}.jpg"
    sheet("№63   /   Сольный выход", [
        (frame(6), "Лёха во втором ряду уже платил за концерт."),
        (frame(45), "Номер на билете сохранился. Деньги вернут."),
        (root/"p1-28.25.jpg", "Соло. Царёв рассказывает, что всего добился сам."),
        (frame(113), "Дуэт. Утюг вспоминает, как они начинали."),
        (frame(135), "Впервые со сцены звучат оба имени."),
        (frame(151), "Виктория просит послушать, кто за камерой."),
    ], dest/"Solo.jpg")
    movie(root, rows, dest/"Solo.mp4", draw=caption, stem="solo", duration=SECONDS)


if __name__ == "__main__":
    clip(Path(sys.argv[1]), Path(sys.argv[2]))
