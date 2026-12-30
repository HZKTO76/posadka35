"""Replay DrawProjector, DrawWaybill, DrawSideJob and DrawDraft with Canvas test doubles.

From unreal/: python3 -B Tests/ProjectorHud.py /path/to/output
--waybill-clip uses ffmpeg with libx264. Requires a C++20 compiler. Optional JPEG previews use Pillow and a local font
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
    source = (CODE / "PosadkaWaybillHud.cpp").read_text(encoding="utf-8")
    start = source.index("void APosadkaHud::DrawWaybill(")
    (work / "WaybillHud.inl").write_text(source[start:], encoding="utf-8")
    exe = work / ("hud.exe" if os.name == "nt" else "hud")
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-Wall", "-Wextra",
                    "-Werror", "-I", CODE, "-I", work, TESTS / "ProjectorHud.cpp",
                    "-o", exe], check=True)
    subprocess.run([exe], cwd=work, check=True)


def rgb(channels):
    def encode(v):
        return round(255 * (1.055 * v**(1/2.4) - .055 if v > .0031308 else 12.92 * v))
    return tuple(encode(float(v)) for v in channels[:3])


def preview(work, dest, fontfile, clip):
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
                form = key.startswith("bill")
                folder = FILM.parent/"Kopirka" if form else FILM
                with Image.open(folder / f"frame{int(frame)}.jpg") as pic:
                    assert pic.size == ((1560, 876) if form else (960, 540))
                    px, py = pic.size
                    cropped = pic.crop((u*px, v*py, (u+du)*px, (v+dv)*py))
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
    sheet("Waybill.jpg", "Два ключа    /    Копирка    /    Команды DrawWaybill из C++",
          (("bill_wrong", "Утюг замечает ошибку в объёме"), ("bill_match", "Передаёт Царёву заказ на эмаль"),
           ("bill_left", "Слева проступает подпись Грома"), ("bill_proof", "Справа видны время и номер фургона")),
          "Оригинальные накладные проекта. Команды Canvas воспроизведены с локальным шрифтом. Наложение света приближённое.")
    sheet("WaybillCompare.jpg", "Копирка    /    Один ракурс, два состояния    /    Команды C++",
          (("bill_neutral", "Царёв держит фонарь прямо"), ("bill_left", "Скользящий свет слева проявляет росчерк"),
           ("nocopy_a", "У «Кубены» без копии"), ("copy_a", "Там же с двумя снимками")),
          "Два прохождения текущей версии. Вывод Canvas воспроизведён с локальным шрифтом. Смешивание света приближённое.")
    if clip:
        with subprocess.Popen([
            "ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
            "-s", "1280x760", "-r", "30", "-i", "pipe:0", "-an", "-c:v", "libx264",
            "-threads", "3", "-pix_fmt", "yuv420p", "-crf", "16", "-movflags", "+faststart",
            dest / "Waybill.mp4"], stdin=subprocess.PIPE) as movie:
            canvas = Image.new("RGB", (1280, 760), "#0c121b")
            ImageDraw.Draw(canvas).text((44, 740),
                "ПОСАДКА 35    /    КОПИРКА    ·    Команды C++ с заменой Canvas и шрифта    ·    ВНЕ UE",
                font=font(17), anchor="lm", fill="#b0c0d5")
            for frame in range(360):
                canvas.paste(render(f"bill{frame}"), (0, 0))
                movie.stdin.write(canvas.tobytes())
        if movie.returncode:
            raise subprocess.CalledProcessError(movie.returncode, movie.args)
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
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--waybill-clip", action="store_true")
    parser.add_argument("--font", default="DejaVuSans.ttf")
    args = parser.parse_args()
    if not args.check and not args.dest:
        parser.error("provide an output folder or --check")
    with tempfile.TemporaryDirectory() as tmp:
        if args.waybill_clip:
            os.environ["P35_WAYBILL_CLIP"] = "1"
        verify(Path(tmp))
        if not args.check:
            preview(Path(tmp), args.dest, args.font, args.waybill_clip)
