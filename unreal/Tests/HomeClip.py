"""№34. Кадры Cycles, звук C++ и титры по журналу постановки. Вне UE."""
import csv
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
with (root / "home-cuts.csv").open(encoding="utf-8") as src:
    cues = list(csv.DictReader(src))
assert len(cues) == 2280 and cues[-1]["choice"] == "1"
assert (root / "home.s16").stat().st_size == 19 * 48000 * 4
assert [i for i, v in enumerate(cues) if not i or v["phase"] != cues[i-1]["phase"]] == [
    0, 288, 600, 852, 1141, 1321, 1657, 1993]
ink, white, mint, gray, gold = "#101921", "#fff8ec", "#72ebce", "#b2c2cf", "#ffce82"


def face(size, bold=False):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size)


body, small, actor, title = face(19), face(13), face(14, True), face(21, True)


def caption(i):
    page = Image.new("RGB", (576, 346), ink)
    with Image.open(root / f"frames/{i:04}.jpg") as shot:
        assert shot.size == (576, 240)
        page.paste(shot, (0, 0))
    row = cues[i * 20]
    phase = int(row["phase"])
    d = ImageDraw.Draw(page)
    d.text((14, 250), row["speaker"], mint, actor)
    note = {1: "Двор Ромы", 2: "Своя Читырка", 3: "Две связки",
            4: "1  Демка      2  Ключ      3  Запись с пожара",
            5: "E     СЕЙЧАС" if row["lit"] == "1" else "Лови бас    /    r02",
            8: "Ответ из окна", 9: "Голос за дверью", 10: "E     Договориться о работе"}[phase]
    d.text((561, 250), note, gold, actor, anchor="ra")
    assert d.textlength(row["line"], body) <= 548
    d.text((14, 275), row["line"], white, body)
    d.text((14, 316), "№34    /    Не глуши     ·     Blender 4.3 Cycles     ·     Вне UE     ·     6 к/с", gray, small)
    d.rectangle((0, 343, int(576 * (i + 1) / 114), 345), mint)
    return page


def movie():
    args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
            "-s", "576x346", "-r", "6", "-i", "-", "-f", "s16le", "-ar", "48000", "-ac", "2",
            "-i", str(root / "home.s16"), "-c:v", "libx264", "-threads", "3", "-crf", "24",
            "-preset", "medium", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "64k",
            "-movflags", "+faststart", str(root / "Home.mp4")]
    with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
        for i in range(114):
            proc.stdin.write(caption(i).tobytes())
        proc.stdin.close()
        if proc.wait():
            raise RuntimeError("ffmpeg")


def contact():
    page = Image.new("RGB", (1168, 904), ink)
    d = ImageDraw.Draw(page)
    d.text((12, 12), "№34     /     Не глуши", white, title)
    d.text((1154, 18), "Blender 4.3 Cycles   ·   Модели и постановка из C++   ·   Вне UE", gray, actor, anchor="ra")
    for i, (time, label) in enumerate([
            ("1.70", "Царёв    /    Снова дома"), ("3.80", "Утюг    /    Знакомый звук мотора"),
            ("5.50", "07    /    Ключи Данка                         35    /    Свои"),
            ("10.40", "1    /    Дать басом под окном Ромы"),
            ("10.20", "2    /    Позвонить соседке"), ("12.50", "3    /    Найти номер фургона")]):
        x, y = 6 + (i % 2) * 580, 54 + (i // 2) * 280
        with Image.open(root / f"t{time}.jpg") as shot:
            page.paste(shot, (x, y))
        d.text((x + 6, y + 249), label, mint if i > 2 else white, actor)
    page.save(root / "Home.jpg", quality=84, optimize=True)


if __name__ == "__main__":
    contact()
    movie()
