"""№62. Кадры Blender, реплики, монтаж и шумы из TourExport. Вызывать из TourReview.sh."""
import array
import csv
from pathlib import Path
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      WIDTH, lines, sheet, shot)
from SuiteClip import FPS, movie

SECONDS = 52
GUIDE = {2: "1   Афиша        2   Ведомость        3   Телефон",
         6: "«Был полный зал». Какая строка её выдаёт?",
         9: "3   Показать видео и вместе потребовать отчёт",
         13: "E    Поставить печать", 16: "E    Дальше, в ДК"}
DETAIL = {1: "Ресторан «Севера»", 2: "На столе", 3: "Афиша", 4: "Ведомость",
          5: "Кадр 3", 6: "Сопоставить", 8: "За чей счёт?", 9: "Решение",
          12: "Двое против Вики", 13: "Штамп", 14: "Билет 02", 16: "Снова два удара"}


def read(root, plan):
    with (root/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == SECONDS*HZ
    clean = plan == 3
    changes = []
    for i, row in enumerate(rows):
        phase = int(row["phase"])
        if not changes or phase != changes[-1][1]:
            changes.append((i, phase))
        assert int(row["tick"]) == i and 401 <= int(row["cut"]) <= 418
        assert int(row["evidence"]) == int(clean)
        assert int(row["seen"]) == int(i >= 1536)+2*int(i >= 2196)+4*int(clean and i >= 2856)
        assert int(row["pick"]) == (plan if i >= 3960 else 0)
        assert int(row["stub"]) == (0 if i < 4992 else 1 if clean else 2)
        assert bool(row["line"]) == bool(row["speaker"]) and None not in row
        if row["line"]:
            lines(row["line"])
    assert changes == ([(0, 1), (864, 2), (960, 3), (1536, 2), (1620, 4), (2196, 2)]
                       + ([(2280, 5), (2856, 2)] if clean else [])
                       + [(2940, 6), (3000, 8), (3864, 9), (3960, 12 if clean else 11),
                          (4824, 13), (4992, 14 if clean else 15), (5568 if clean else 5280, 16)])
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase = int(row["phase"])
    d.text((14, HEIGHT+9), row["speaker"] or "УТЮГ", MINT, ACTOR)
    d.text((WIDTH-14, HEIGHT+9), DETAIL[phase], AMBER, ACTOR, anchor="ra")
    cue = row["line"] or GUIDE[phase]
    if phase == 2 and int(row["seen"]) == 7:
        cue = "E   Сопоставить факты"
    parts = lines(cue)
    for j, part in enumerate(parts):
        d.text((14, (270 if len(parts) > 1 else 280)+22*j), part, PAPER, BODY)
    if phase == 13:
        x = 276+round(200*float(row["elapsed"]))
        d.rectangle((276, 287, 556, 297), DIM)
        d.rectangle((420, 287, 492, 297), MINT)
        d.rectangle((x-2, 282, x+2, 302), AMBER)
    d.text((14, 333), "№62   ·   Blender Cycles вне UE   ·   Шумы из C++   ·   Без озвучки", DIM, SMALL)
    d.text((WIDTH-14, 333), f"{i//FPS:02} / {SECONDS} с", DIM, SMALL, anchor="ra")
    return page


def clip(root, dest):
    dest.mkdir(parents=True, exist_ok=True)
    rows = read(root, 3)
    other = read(root, 2)
    assert all(r["line"] == a["line"] for r, a in zip(rows[:2280], other[:2280]))
    pcm = array.array("h", (root/"tour.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == SECONDS*96000 and 400 < max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    with (dest/"tour-cuts.csv").open("w", encoding="utf8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["plan", "seconds", "phase", "cut", "speaker", "line"])
        for plan, run in ((2, other), (3, rows)):
            last = None
            for i, row in enumerate(run):
                now = tuple(row[k] for k in ("phase", "cut", "speaker", "line"))
                if now != last:
                    writer.writerow((plan, f"{i/HZ:.2f}", *now))
                last = now
    def frame(i):
        return root/f"frames/{i:04}.jpg"
    sheet("№62   /   Тур за один день", [
        (frame(2), "Вика звонит за завтраком. Царёв смотрит во двор."),
        (frame(81), "Кадр с Бпанчиком. На стене видна дата афиши."),
        (frame(57), "Продано 240 билетов. На входе не пробили ни одного."),
        (frame(155), "Друзья требуют отчёт. В нём их же фамилии."),
        (root/"p2-43.00.jpg", "Печать легла раньше времени. Касса откажет."),
        (frame(172), "Второй корешок. По нему можно вернуть деньги."),
    ], dest/"Tour.jpg")
    movie(root, rows, dest/"Tour.mp4", draw=caption, stem="tour", duration=SECONDS)


if __name__ == "__main__":
    clip(Path(sys.argv[1]), Path(sys.argv[2]))
