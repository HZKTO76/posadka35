"""№64. Кадры Blender, реплики, монтаж и шумы из CinemaExport. Вызывать из CinemaReview.sh."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      WIDTH, lines, sheet, shot)
from SuiteClip import FPS, movie

SECONDS = 38
DETAIL = {1: "Аппаратная ДК", 2: "У пульта", 4: "Что осталось на записи",
          6: "Копия для Ромы", 7: "Копия готова"}


def read(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == SECONDS*HZ
    changes = []
    for i, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or phase != changes[-1][1]:
            changes.append((i, phase))
        assert int(row["tick"]) == i and 442 <= int(row["cut"]) <= 462
        assert int(row["friend"]) == int((plan == 2) != (i >= 2160))
        first, second = (1392, 2448) if plan == 2 else (1104, 2736)
        assert int(row["hit"]) == int(first <= i < 2304 or i >= second)
        assert int(row["pick"]) == (plan if i >= 3600 else 0)
        assert int(row["clean"]) == int(row["seen"]) == (
            3 if i >= 2880 else (2 if plan == 2 else 1) if i >= 1536 else 0)
        assert bool(row["line"]) == bool(row["speaker"]) and None not in row
        if row["line"]:
            lines(row["line"])
    assert changes == [(0, 1), (864, 2), (960, 3), (1536, 4), (2112, 2),
                       (2304, 3), (2880, 4), (3456, 2), (3600, 6), (4464, 7)]
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, friend, seen = (int(row[k]) for k in ("phase", "friend", "seen"))
    role = "УТЮГ" if friend else "ЦАРЁВ"
    d.text((14, HEIGHT+9), row["speaker"] or role, MINT, ACTOR)
    cue = row["line"]
    if phase == 3:
        clock = float(row["elapsed"])
        beat = 3.6 if friend else 1.2
        hit = int(row["hit"])
        action = "Зеркало" if friend else "Звук"
        head = f"{role}   /   {action}   /   {clock:.1f} с"
        if not cue:
            if clock >= 4:
                cue = "[За камерой дважды усмехаются]"
            elif hit:
                cue = "Стоп-кадр" if friend else "Музыка стихает"
            else:
                cue = "E    Поймать блик" if friend else "E    Убрать мешап"
        centre = round(18+540*beat/4.8)
        x = round(18+540*clock/4.8)
        d.rectangle((18, 312, 558, 314), DIM)
        d.rectangle((centre-25, 309, centre+25, 317), DIM if hit else MINT)
        d.rectangle((x-2, 305, x+2, 321), AMBER)
    else:
        head = DETAIL[phase]
        if phase == 2:
            cue = ("3    Свести по времени и скрыть лица" if seen == 3 else
                   "E    Проверить зеркало" if friend else
                   "Tab    Уступить место Утюгу" if seen else "E    Включить запись")
        elif phase == 7:
            cue = "E    Принять копию"
    assert ACTOR.getlength(head) < 380
    d.text((WIDTH-14, HEIGHT+9), head, AMBER, ACTOR, anchor="ra")
    parts = lines(cue)
    for j, part in enumerate(parts):
        d.text((14, (270 if len(parts) > 1 else 278)+22*j), part, PAPER, BODY)
    d.text((14, 333), "№64   ·   Blender Cycles вне UE   ·   r02.mp3 и шумы C++   ·   Без озвучки", DIM, SMALL)
    d.text((WIDTH-14, 333), f"{i//FPS:02} / {SECONDS} с", DIM, SMALL, anchor="ra")
    return page


def hand(before, after, target):
    page = Image.new("RGB", (1168, 322), INK)
    d = ImageDraw.Draw(page)
    d.text((12, 11), "№64   /   Крупный план  ·  22,75 с", PAPER, ACTOR)
    d.text((1154, 11), "Blender Cycles   ·   Сетка C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    for i, (image, title) in enumerate(((before, "Первая постановка   /   d12fcef8"),
                                       (after, "После правки   /   Скруглены основания пальцев"))):
        x = 6 + i*580
        page.paste(shot(image), (x, 40))
        d.text((x+5, 290), title, MINT if i else PAPER, ACTOR)
    page.save(target, quality=91, optimize=True)


def clip(root, dest):
    dest.mkdir(parents=True, exist_ok=True)
    rows = read(root, 3)
    runs = (read(root, 1), read(root, 2), rows)
    pcm = array.array("h", (root/"cinema.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == SECONDS*96000 and 400 < max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    with (dest/"cinema-cuts.csv").open("w", encoding="utf8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["plan", "seconds", "phase", "cut", "friend", "hit", "speaker", "line"])
        for plan, run in enumerate(runs, start=1):
            last = None
            for i, row in enumerate(run):
                now = tuple(row[k] for k in ("phase", "cut", "friend", "hit", "speaker", "line"))
                if now != last:
                    writer.writerow((plan, f"{i/HZ:.2f}", *now))
                last = now
    def frame(i):
        return root/f"frames/{i:04}.jpg"
    sheet("№64   /   Человек за кадром", [
        (frame(6), "После концерта. Утюг ещё в бабочке."),
        (frame(15), "Виктория принесла диск из отеля."),
        (frame(35), "Царёв снимает мешап с записи."),
        (frame(49), "У микрофона кто-то смеётся."),
        (frame(91), "Утюг ловит блик в зеркале."),
        (frame(111), "Клюв над волной. Как на чеке Каспера."),
    ], dest/"Cinema.jpg")
    sheet("№64   /   Детали аппаратной", [
        (root/"base1.50.jpg", "Без проектора"),
        (frame(6), "С проектором"),
        (root/"base5.50.jpg", "Без экрана с уликами"),
        (frame(22), "Кадр с конвертом и перстнем"),
        (root/"base8.75.jpg", "Положение руки Царёва без пульта"),
        (frame(35), "Рука на ползунке музыки"),
    ], dest/"CinemaSet.jpg")
    movie(root, rows, dest/"Cinema.mp4", draw=caption, stem="cinema", duration=SECONDS)


if __name__ == "__main__":
    source, output = map(Path, sys.argv[1:3])
    clip(source, output)
    if len(sys.argv) == 4:
        hand(Path(sys.argv[3]), source/"frames/0091.jpg", output/"Hand.jpg")
