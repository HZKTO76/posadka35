"""№36. Кадры Cycles, звук C++ и титры по журналу постановки. Вне UE."""
import csv
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
with (root / "spot-cuts.csv").open(encoding="utf-8") as src:
    cues = list(csv.DictReader(src))
assert len(cues) == 2640 and cues[-1]["choice"] == "1"
assert (root / "spot.s16").stat().st_size == 22 * 48000 * 4
assert [i for i, v in enumerate(cues) if not i or v["phase"] != cues[i-1]["phase"]] == [
    0, 336, 672, 961, 1621, 2029, 2377]
ink, white, mint, gray, gold = "#101921", "#fff8ec", "#72ebce", "#b2c2cf", "#ffce82"


def face(size, bold=False):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size)


body, small, actor, title = face(18), face(12), face(14, True), face(21, True)


def caption(i):
    page = Image.new("RGB", (576, 346), ink)
    with Image.open(root / f"frames/{i:04}.jpg") as shot:
        assert shot.size == (576, 240)
        page.paste(shot, (0, 0))
    row = cues[i * 20]
    phase = int(row["phase"])
    d = ImageDraw.Draw(page)
    d.text((14, 250), row["speaker"], mint, actor)
    note = {1: "БПАН    /    Площадь у ДК", 2: "Читырка", 3: "1    Бпанчик       2    Царёв",
            4: "E     СЕЙЧАС" if row["lit"] == "1" else "Снято" if float(row["elapsed"]) >= 4. else "Следи за ритмом    /    r02",
            6: "Бпанчик", 7: "После показа", 8: "E    Утвердить кадр" if float(row["elapsed"]) >= .6 else "1    Переснять"}[phase]
    if phase == 4:
        elapsed = float(row["elapsed"])
        d.rectangle((14, 301, 562, 305), "#334553")
        for cue in (1., 2.5, 4.):
            x = 14+round(cue/5.5*548)
            d.rectangle((x-20, 301, x+20, 305), mint if elapsed <= cue+.2 else gray)
        x = 14+round(elapsed/5.5*548)
        d.rectangle((x-1, 298, x+1, 308), gold)
    d.text((561, 250), note, gold, actor, anchor="ra")
    assert d.textlength(row["line"], body) <= 548
    d.text((14, 275), row["line"], white, body)
    d.text((14, 316), "№36    /    Сантиметр славы     ·     Blender 4.3 Cycles     ·     Вне UE     ·     6 к/с", gray, small)
    d.rectangle((0, 343, int(576 * (i + 1) / 132), 345), mint)
    return page


def movie():
    args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
            "-s", "576x346", "-r", "6", "-i", "-", "-f", "s16le", "-ar", "48000", "-ac", "2",
            "-i", str(root / "spot.s16"), "-c:v", "libx264", "-threads", "3", "-crf", "24",
            "-preset", "medium", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "64k",
            "-movflags", "+faststart", str(root / "Spot.mp4")]
    with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
        for i in range(132):
            proc.stdin.write(caption(i).tobytes())
        proc.stdin.close()
        if proc.wait():
            raise RuntimeError("ffmpeg")


def contact():
    page = Image.new("RGB", (1168, 904), ink)
    d = ImageDraw.Draw(page)
    d.text((12, 12), "№36     /     Сантиметр славы", white, title)
    d.text((1154, 18), "Blender 4.3 Cycles   ·   Модели и постановка из C++   ·   Вне UE", gray, actor, anchor="ra")
    for i, (source, label) in enumerate([
            ("frames/0003", "01    /    ДК и обе машины"), ("frames/0011", "02    /    Ведёт Утюг"),
            ("frames/0066", "03    /    Ход кузова 55 мм"), ("frames/0076", "04    /    Бпанчик на своей"),
            ("t12.64", "05    /    Уступить Читырке центр"), ("t12.67", "06    /    Без стоек на машине брата")]):
        x, y = 6 + (i % 2) * 580, 54 + (i // 2) * 280
        with Image.open(root / f"{source}.jpg") as shot:
            page.paste(shot, (x, y))
        d.text((x + 6, y + 249), label, mint if i > 2 else white, actor)
    page.save(root / "Spot.jpg", quality=84, optimize=True)


if __name__ == "__main__":
    contact()
    movie()
