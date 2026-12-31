"""№45. Утюг возвращает ключи. Титры и стерео по тактам из SpareExport.cpp."""
from pathlib import Path
from PIL import Image, ImageDraw
import array
import csv
import sys

from DuetClip import (
    WIDTH, HZ, FPS, CANVAS, AMBER, MINT, DIM, INK, PAPER, ACTOR, BODY, SMALL,
    shot, lines, movie, sheet,
)

SECONDS = 38
SEGMENTS = [(0, 1), (720, 2), (780, 3), (1020, 2), (1080, 3), (1320, 2), (1380, 3),
            (1620, 2), (1680, 4), (2160, 5), (2220, 6), (2700, 8), (3180, 9), (3240, 10),
            (3960, 11), (4440, 12)]


def sources(folder):
    with (folder / "spare-cuts.csv").open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    phases = []
    last = 16.
    assert len(rows) == SECONDS * HZ
    for i, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == i
        phase = int(row["phase"])
        if not phases or phases[-1][1] != phase:
            phases.append((i, phase))
        assert abs(float(row["elapsed"]) - (i-phases[-1][0])/HZ) < .0001
        assert 224 <= int(row["cut"]) <= 237
        assert int(row["choice"]) == int(i >= 3240)
        assert int(row["take"]) == int(i >= 2700)
        assert int(row["lit"]) == int(2316 <= i < 2364)
        assert row["line"] and bool(row["speaker"]) == (phase in (1, 3, 4, 8, 10, 11))
        assert max(map(BODY.getlength, lines(row["line"]))) <= 546
        y = float(row["blue_y"])
        assert -37 <= y <= last and last - y < .83
        if i <= 3336:
            assert y == 16.
        elif i >= 3432:
            assert y == -37.
        last = y
    assert phases == SEGMENTS
    samples = array.array("h")
    with (folder / "spare.s16").open("rb") as stream:
        samples.frombytes(stream.read())
    if sys.byteorder != "little":
        samples.byteswap()
    assert len(samples) == SECONDS * 96000
    # Удар пятака и два удара у ворот. На диктофоне есть те же три атаки.
    for start in (2220, 2700):
        for cue in (120, 360, 420):
            p = (start+cue)*800
            assert max(map(abs, samples[p:p+800])) > 3400
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    name = row["speaker"] or {2: "ОСМОТР", 5: "ДИКТОФОН", 6: "ЗАПИСЬ", 9: "КЛЮЧ", 12: "ИТОГ"}[phase]
    note = {1: "Сдача мелочью    /    Двор мастерской", 2: "1   Синяя бирка    2   Красная    3   Пятак",
            3: "У стола", 4: "Связка для Мамы", 5: "1    Крутить     2    Пропустить",
            6: "Метка поставлена" if elapsed > 1 else "E    Сейчас" if row["lit"] == "1" else "E    В жёлтой зоне",
            8: "Диктофон    /    Первый дубль", 9: "1   Царёв    2   Бардачок    3   БПАН", 10: "Ключ другу",
            11: "К переезду", 12: "E    К Дюше" if elapsed >= .8 else "1    Передумать"}[phase]
    assert ACTOR.getlength(name) + ACTOR.getlength(note) < 535
    d.text((14, 248), name, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts) > 1 else 278)+22*j), part, PAPER, BODY)
    if phase == 6 and elapsed <= 1:
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((14+round(547*.8/1.2), 320, 561, 324), AMBER)
        x = 14+round(547*elapsed/1.2)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№45    ·    Blender Cycles вне UE    ·    Шумы из C++    ·    Без озвучки"
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//(SECONDS*FPS), CANVAS[1]-1), MINT)
    return page


def contacts(root, output):
    def at(t):
        return root / f"frames/{round(t*FPS):04}.jpg"
    sheet("№45   /   Сдача мелочью", [
        (at(1), "Утюг и Царёв    /    У мастерской Мамы"),
        (at(12.5), "Связка для Мамы    /    Три ключа от ворот"),
        (at(19.5), "Первый удар    /    Утюг раскрутил пятак"),
        (at(28.8), "1    Отдать запасной ключ Царёву"),
        (root / "route-2.jpg", "2    Спрятать в бардачке Читырки"),
        (root / "route-3.jpg", "3    Передать дежурному БПАН"),
    ], output / "Spare.jpg")
    if (root / "prev-t3.00.jpg").exists():
        views = []
        for t, label in [(3, "Утюг"), (5, "Царёв"), (12.5, "Связка")]:
            views.append((root / f"prev-t{t:.2f}.jpg", f"Первый проход    /    {label}"))
            views.append((at(t), f"После правки    /    {label}"))
        sheet("№45   /   Крупные планы", views, output / "Framing.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    dest = Path(sys.argv[2]) if len(sys.argv)>2 else source
    dest.mkdir(exist_ok=True, parents=True)
    cues = sources(source)
    contacts(source, dest)
    movie(source, cues, dest / "Spare.mp4", seconds=SECONDS, audio_name="spare.s16", draw=caption)
