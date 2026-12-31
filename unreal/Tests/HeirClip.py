"""№65. Кадры Blender, реплики, монтаж и шумы из HeirExport. Вызывать из HeirReview.sh."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      WIDTH, lines, sheet, shot)
from SuiteClip import FPS, movie

SECONDS = 36
DETAIL = {1: "Встреча у Кубены", 2: "Диктофон", 5: "Кто заказал концерт",
          6: "Копия для Ромы", 7: "Секунда до смеха", 8: "Звонок Антона", 9: "Ключи от Читырки"}


def read(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == SECONDS*HZ
    changes = []
    for i, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or phase != changes[-1][1]:
            changes.append((i, phase))
        assert int(row["tick"]) == i and 463 <= int(row["cut"]) <= 479
        assert int(row["copy"]) == plan and not int(row["help"])
        assert int(row["hit"]) == int(i >= 1248)
        assert int(row["heard"]) == int(i >= 1536)
        assert int(row["pick"]) == (plan if i >= 2784 else 0)
        assert bool(row["line"]) == bool(row["speaker"]) and None not in row
        if row["line"]:
            lines(row["line"])
    assert changes == [(0, 1), (864, 2), (960, 3), (1536, 5),
                       (2688, 6), (2784, 7), (3360, 8), (4224, 9)]
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    d.text((14, HEIGHT+9), row["speaker"] or "ЦАРЁВ", MINT, ACTOR)
    cue = row["line"]
    if phase == 3:
        clock, hit = float(row["elapsed"]), int(row["hit"])
        head = f"Перемотка   /   {clock:.1f} с"
        if hit:
            cue = ("[Снова тот же смешок]" if clock >= 4 else
                   "[Вдох перед смехом]" if clock >= 3.3 else "На секунду назад")
        else:
            cue = "E    Вернуть на секунду перед смехом"
        centre = 288
        x = round(18+540*clock/4.8)
        d.rectangle((18, 312, 558, 314), DIM)
        d.rectangle((centre-25, 309, centre+25, 317), DIM if hit else MINT)
        d.rectangle((x-2, 305, x+2, 321), AMBER)
    else:
        head = DETAIL[phase]
        cue = {2: "E    Включить запись", 6: "3    Оставить копию с меткой времени без лиц",
               9: "E    Подтвердить и ехать к Антону"}.get(phase, cue)
    assert ACTOR.getlength(head) < 380
    d.text((WIDTH-14, HEIGHT+9), head, AMBER, ACTOR, anchor="ra")
    parts = lines(cue)
    for j, part in enumerate(parts):
        d.text((14, (270 if len(parts) > 1 else 278)+22*j), part, PAPER, BODY)
    d.text((14, 333), "№65   ·   Blender Cycles вне UE   ·   Шумы C++   ·   Без озвучки", DIM, SMALL)
    d.text((WIDTH-14, 333), f"{i//FPS:02} / {SECONDS} с", DIM, SMALL, anchor="ra")
    return page


def clip(root, dest):
    dest.mkdir(parents=True, exist_ok=True)
    rows = read(root, 3)
    runs = (read(root, 1), read(root, 2), rows)
    pcm = array.array("h", (root/"heir.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == SECONDS*96000 and 400 < max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    with (dest/"heir-cuts.csv").open("w", encoding="utf8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["plan", "seconds", "phase", "cut", "copy", "hit", "speaker", "line"])
        for plan, run in enumerate(runs, start=1):
            last = None
            for i, row in enumerate(run):
                now = tuple(row[k] for k in ("phase", "cut", "copy", "hit", "speaker", "line"))
                if now != last:
                    writer.writerow((plan, f"{i/HZ:.2f}", *now))
                last = now
    def frame(i):
        return root/f"frames/{i:04}.jpg"
    sheet("№65   /   Наследник", [
        (frame(4), "Рома ждёт у пешеходного моста."),
        (frame(42), "Вернуть одну секунду до смеха."),
        (frame(63), "Наследник пароходства?"),
        (frame(74), "Он заказал концерт памяти Сани."),
        (frame(84), "И за аренду ДК обещал заплатить."),
        (frame(125), "Антон просит Утюга приехать одного."),
    ], dest/"Heir.jpg")
    sheet("№65   /   Берег и реквизит", [
        (root/"base1.00.jpg", "Основа берега"),
        (frame(4), "Мост и подход от Читырки"),
        (root/"base10.50.jpg", "Камера Ромы без реквизита"),
        (frame(42), "Диктофон в руке"),
        (root/"base31.25.jpg", "Звонок без реквизита"),
        (frame(125), "Звонок Антона"),
    ], dest/"HeirSet.jpg")
    movie(root, rows, dest/"Heir.mp4", draw=caption, stem="heir", duration=SECONDS)


if __name__ == "__main__":
    source, output = map(Path, sys.argv[1:3])
    clip(source, output)
