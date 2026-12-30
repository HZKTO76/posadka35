"""Replay DrawProjector, DrawSideJob and DrawDraft commands with Canvas test doubles.

From unreal/: python3 -B Tests/ProjectorHud.py /path/to/output
Requires a C++20 compiler. Optional JPEG previews use Pillow and a local font
(--font /path/to/font.ttf). Use --check to run only the C++ assertions.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

TESTS = Path(__file__).resolve().parent
CODE = TESTS.parent / "Source/Posadka35"
FILM = TESTS.parent / "Content/PosadkaStory/Projector"


def verify(work):
    source = (CODE / "PosadkaProjectorHud.cpp").read_text(encoding="utf-8")
    start = source.index("void APosadkaHud::DrawProjector(")
    (work / "ProjectorHud.inl").write_text(source[start:], encoding="utf-8")
    exe = work / ("hud.exe" if os.name == "nt" else "hud")
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra",
                    "-Werror", "-I", CODE, "-I", work, TESTS / "ProjectorHud.cpp",
                    "-o", exe], check=True)
    subprocess.run([exe], cwd=work, check=True)


def rgb(channels):
    def encode(v):
        return round(255 * (1.055 * v**(1/2.4) - .055 if v > .0031308 else 12.92 * v))
    return tuple(encode(float(v)) for v in channels[:3])


def preview(work, dest, fontfile):
    from PIL import Image, ImageDraw, ImageFont

    def font(size):
        return ImageFont.truetype(fontfile, max(int(size), 1))

    def render(key):
        image = Image.new("RGB", (1280, 720))
        draw = ImageDraw.Draw(image)
        stream = (work / (key+".txt")).read_text(encoding="utf-8")
        for cmd in stream.splitlines():
            op, *a = cmd.split(" ", 10)
            if op == "B":
                x, y, w, h = map(float, a[:4])
                draw.rectangle((round(x), round(y), round(x+w)-1, round(y+h)-1),
                               fill=rgb(a[4:]))
            elif op == "S":
                draw.line(tuple(map(float, a[:4])), fill=rgb(a[5:]), width=round(float(a[4])))
            elif op == "T":
                frame, x, y, w, h, u, v, du, dv, alpha = map(float, a)
                with Image.open(FILM / f"frame{int(frame)}.jpg") as pic:
                    assert pic.size == (960, 540)
                    cropped = pic.crop((u*960, v*540, (u+du)*960, (v+dv)*540))
                    size = (round(w), round(h))
                    image.paste(cropped.resize(size, Image.Resampling.LANCZOS),
                                (round(x), round(y)), Image.new("L", size, round(255*alpha)))
            elif op == "L":
                x, y, size, limit, center = map(float, a[:5])
                face = font(size*.89)
                if face.getlength(a[9]) > limit:
                    face = font(face.size * limit / face.getlength(a[9]))
                draw.text((x, y), a[9], font=face, anchor="mm" if center else "lm",
                          fill=rgb(a[5:9]))
            else:
                raise ValueError(cmd)
        return image

    def sheet(filename, title, rows, footnote):
        board = Image.new("RGB", (1628, 1070), "#0c121b")
        top = ImageDraw.Draw(board)
        top.text((12, 23), title+"    /    вне UE", font=font(21), anchor="lm", fill="#eef3ff")
        for i, (key, label) in enumerate(rows):
            x, y = 10+(i%2)*808, 52+(i//2)*504
            board.paste(render(key).resize((800, 450), Image.Resampling.LANCZOS), (x, y))
            top.text((x, y+458), f"{i+1}    {label}", font=font(21), fill="#ebcb8c")
        top.text((12, 1039), footnote, font=font(21), fill="#b0c0d5")
        board.save(dest / filename, quality=94, subsampling=0)

    dest.mkdir(parents=True, exist_ok=True)
    sheet("ProjectorHud.jpg", "Кинозал ДК    /    Проверка команд DrawProjector из C++",
          (("first", "Царёв выбирает кадр"), ("pair", "Утюг сравнивает катушки"),
           ("align", "Начало совмещения"), ("holding", "Удержание на совпавшей паре")),
          "Снимки вагонов из Blender Cycles. Текст и вывод Canvas воспроизведены локально с заменой шрифта.")
    sheet("SideJobHud.jpg", "Поручения    /    Проверка команд DrawSideJob из C++",
          (("mix", "Обе развилки в гараже"), ("mixhold", "Копирование записи"),
           ("waiting", "Вызов сменщика"), ("keyshold", "Передача ключей")),
          "Состояния из SideJob::Tick. Команды Canvas воспроизведены локально с заменой шрифта.")
    sheet("DraftHud.jpg", "Черновики Царёва    /    Проверка команд DrawDraft из C++",
          (("start_a", "Начало пути, за рулём Царёв"), ("start_b", "Та же запись у Утюга"),
           ("station_a", "Перед съёмкой у вокзала"), ("square_b", "На площади с Утюгом")),
          "Текст из PosadkaStory::Draft. Команды Canvas воспроизведены локально с заменой шрифта.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dest", nargs="?", type=Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--font", default="DejaVuSans.ttf")
    args = parser.parse_args()
    if not args.check and not args.dest:
        parser.error("provide an output folder or --check")
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(tmp))
        if not args.check:
            preview(Path(tmp), args.dest, args.font)
