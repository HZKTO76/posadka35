"""№42. Титры для 34 с в материнском дворе по экспорту LetterExport, вариант 4."""
from pathlib import Path
from PIL import Image, ImageDraw
import array
import csv
import sys

from DuetClip import (
    WIDTH, HZ, STEP, FPS, CANVAS, AMBER, MINT, DIM, INK, PAPER, ACTOR, BODY, SMALL,
    shot, lines, movie, sheet,
)

SECONDS = 34
FRAMES = FPS * SECONDS
SEGMENTS = [(0, 1), (480, 2), (792, 3), (1176, 5), (1560, 6), (1992, 7),
            (2041, 8), (3001, 9), (3481, 10), (3865, 11)]


def sources(folder):
    with (folder / "letter-cuts.csv").open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    assert len(rows) == SECONDS * HZ
    segments = []
    for i, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == i
        phase = int(row["phase"])
        if not segments or segments[-1][1] != phase:
            segments.append((i, phase))
        assert abs(float(row["elapsed"]) - (i-segments[-1][0])/HZ) < .0001
        assert 193 <= int(row["cut"]) <= 203
        assert int(row["choice"]) == 3 * (i >= 2041)
        assert int(row["done"]) == (i >= 792) + (i >= 1176)
        assert int(row["hit"]) == int(661 <= i < 792 or 1045 <= i < 1176)
        assert int(row["lit"]) == int(630 <= i <= 660 or 1014 <= i <= 1044)
        assert row["line"] and bool(row["speaker"]) == (phase not in (2, 3, 7, 11))
        assert max(map(BODY.getlength, lines(row["line"]))) <= 546
    assert segments == SEGMENTS
    samples = array.array("h")
    with (folder / "letter.s16").open("rb") as stream:
        samples.frombytes(stream.read())
    assert len(samples) == SECONDS*96000
    for tick in (660, 1044):
        begin = tick * (96000 // HZ)
        assert max(map(abs, samples[begin-25*96:begin])) == 0
        for ear in range(2):
            assert max(map(abs, samples[begin+ear:begin+30*96:2])) > 2800
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    name = row["speaker"] or {2: "СКОБА", 3: "ПЕТЛЯ", 7: "ВЫБОР", 11: "ИТОГ"}[phase]
    qte = "Принято" if row["hit"] == "1" else "E    Сейчас" if row["lit"] == "1" else "E    В цветной зоне"
    note = {1: "Мам, это я    /    Двор на Ворошилова", 2: qte, 3: qte, 5: "Калитка закрывается",
            6: "У крыльца", 7: "1    Правда      2    Вахта      3    Письмо",
            8: "Письмо из колонии", 9: "Запасной ключ", 10: "К первой смене",
            11: "E    Завершить встречу" if elapsed >= .8 else "1    Ответить иначе"}[phase]
    assert ACTOR.getlength(name) + ACTOR.getlength(note) < 535
    d.text((14, 248), name, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts)>1 else 278)+22*j), part, PAPER, BODY)
    if phase in (2, 3):
        at = 1.5 if phase == 2 else 2.1
        def column(t):
            return 14 + round(547 * min(1., t/(at+1.1)))
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((column(at-.25), 320, column(at+.35), 324), MINT if row["hit"] == "1" else AMBER)
        x = column(at if row["hit"] == "1" else elapsed)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№42   ·   Blender Cycles вне UE   ·   Позиции и шумы из С++   ·   Без озвучки"
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def contacts(root, output):
    times = [(1., "Вымышленный двор на Ворошилова"), (5.83, "Скоба и просевшая створка"),
             (9.0, "Утюг сажает штифт"), (18., "Царёв узнаёт на конверте номер 035"),
             (21.67, "«Я её сам поправлю»"), (26.5, "Запасной ключ от бокса Мамы")]
    sheet("№42   /   Мам, это я", [
        (root / f"frames/{round(t*FPS):04}.jpg", f"{t:.2f} с    /    {text}") for t, text in times
    ], output / "Letter.jpg")
    if (root / "v1-1.00.jpg").exists():
        views = []
        for t, label in [("1.00", "Калитка и свет на крыльце"), ("3.00", "Свет на лице Утюга"),
                         ("18.00", "Читаемость оттиска на письме")]:
            views.append((root / f"v1-{t}.jpg", f"Первый проход    /    {label}"))
            views.append((root / f"frames/{round(float(t)*FPS):04}.jpg", f"После правки    /    {label}"))
        sheet("№42   /   Рабочее сравнение", views, output / "Porch.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    dest = Path(sys.argv[2]) if len(sys.argv)>2 else source
    dest.mkdir(exist_ok=True, parents=True)
    cues = sources(source)
    contacts(source, dest)
    movie(source, cues, dest / "Letter.mp4", seconds=SECONDS, audio_name="letter.s16", draw=caption)
