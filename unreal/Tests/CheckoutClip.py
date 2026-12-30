"""Короткая проверка №33. Кадры Cycles, геометрия и монтаж игры, подписи стенда."""
import csv
import sys
from pathlib import Path
import subprocess

from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
with (root / "checkout-cuts.csv").open(encoding="utf-8") as source:
    cuts = list(csv.DictReader(source))
assert len(cuts) == 1440 and cuts[-1]["choice"] == "3"
assert (root / "checkout.s16").stat().st_size == 12 * 48000 * 4
assert [int(r["tick"]) for i, r in enumerate(cuts) if not i or r["phase"] != cuts[i - 1]["phase"]] == [
    0, 312, 473, 977, 1165]
ink, milk, mint, gray, gold = "#101921", "#fff8ec", "#72ebce", "#b2c2cf", "#ffce82"


def face(size, bold=False):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size)


body, small, lead, title = face(20), face(14), face(15, True), face(23, True)
width, height = 672, 280


def caption(i):
    sheet = Image.new("RGB", (width, height + 104), ink)
    with Image.open(root / f"frames/{i:04}.jpg") as shot:
        assert shot.size == (width, height)
        sheet.paste(shot, (0, 0))
    d = ImageDraw.Draw(sheet)
    row = cuts[i * 20]
    stage = int(row["phase"])
    now = row["lit"] == "1"
    d.text((19, 294), "УТЮГ" if row["speaker"] == "1" else "ЦАРЁВ", mint, lead)
    assert d.textlength(row["line"], body) <= 536
    d.text((117, 289), row["line"], milk, body)
    notes = {1: "Мотель «Старлет»    /    Выезд до полудня",
             2: "Дождаться щелчка замка", 4: "1   Сумка         2   Данк         3   Вывести всех с БПАН",
             5: "Дождаться второго гудка", 7: "Дальше    /    Встреча с колонной на Пустораменской"}
    d.text((19, 323), notes[stage], gold if stage in (2, 4, 5) else milk, lead)
    if stage in (2, 5):
        d.text((650, 323), "E    СЕЙЧАС" if now else "ЖДИ", gold if now else gray, lead, anchor="ra")
    d.text((19, 354), "№33    /    Blender 4.3 Cycles    ·    Сетки и звук из C++    ·    Вне UE    ·    6 к/с", gray, small)
    d.rectangle((0, 381, int(width * (i + 1) / 72), 383), mint)
    return sheet


def clip():
    args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
            "-s", "672x384", "-r", "6", "-i", "-", "-f", "s16le", "-ar", "48000", "-ac", "2",
            "-i", str(root / "checkout.s16"), "-c:v", "libx264", "-threads", "3", "-crf", "23",
            "-preset", "medium", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "64k",
            "-movflags", "+faststart", str(root / "Checkout.mp4")]
    with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
        for i in range(72):
            proc.stdin.write(caption(i).tobytes())
        proc.stdin.close()
        if proc.wait():
            raise RuntimeError("ffmpeg")


def compare():
    page = Image.new("RGB", (1360, 706), ink)
    d = ImageDraw.Draw(page)
    d.text((8, 12), "№33    /    Вход в «Старлет»", milk, title)
    d.text((1352, 16), "Одинаковые камеры, свет и позы героев    ·    Blender 4.3 Cycles    ·    Вне UE",
           gray, lead, anchor="ra")
    for x, prefix, label in [(6, "base", "Только прежняя стойка и зал"),
                             (682, "t", "Добавлены двор, двое в масках и роллета")]:
        d.text((x + 3, 56), label, mint if prefix == "t" else gray, lead)
        for y, t in [(89, "2.80"), (374, "3.19")]:
            with Image.open(root / f"{prefix}{t}.jpg") as shot:
                page.paste(shot, (x, y))
    d.text((10, 669), "Сверху  2,80 с     /     Снизу  3,19 с     ·     Сравнение состава декорации, без игрового интерфейса", gray, lead)
    page.save(root / "Checkout.jpg", quality=85, optimize=True)


if __name__ == "__main__":
    compare()
    clip()
