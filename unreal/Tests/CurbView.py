"""Ступенька при отмене встречи. Из unreal/ с NumPy, Pillow, FFmpeg.
Собрать FaceStage с FLAGS="-O1 -pipe -DP35_CURB_VIEW" и P35_CURB_MESH=new.bin.
Повторить с PosadkaPlant.h из feba4d3 в каталоге стенда, добавив к FLAGS
-DP35_CURB_BASELINE и указав P35_CURB_MESH=old.bin. Исходники героя одинаковы.
python3 -B Tests/CurbView.py old.bin new.bin Step.mp4
Для одного кадра с максимальным проникновением укажите Step.jpg.

У другой кромки используйте Tests/StepEdge.cpp с -DP35_EDGE_VIEW и теми же
переменными P35_CURB_MESH. Для базы добавьте -I OLD до -I Source/Posadka35
с PosadkaPlant.h из bbaafdb, а также -DP35_BEFORE_CURB.
python3 -B Tests/CurbView.py --other-side old.bin new.bin Side.mp4

Первый открытый кадр встречи. Собрать FaceStage с -DP35_REVEAL_VIEW,
для базы добавить -DP35_BEFORE_REVEAL и -I OLD с PosadkaPlant.h из c5b4bf8.
python3 -B Tests/CurbView.py --reveal old.bin new.bin Reveal.jpg
Для StepSweep --diagonal с -DP35_DIAGONAL_VIEW и P35_CURB_MESH
python3 -B Tests/CurbView.py --diagonal old.bin new.bin Slant.jpg
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryFile

import numpy as np
from PIL import Image, ImageDraw
from FaceStage import Moment


def load(path, count):
    with path.open("rb") as src:
        nv, ni = np.fromfile(src, "<u4", 2)
        triangles = np.fromfile(src, "<u2", ni).reshape(-1, 3)
        vertices = np.fromfile(src, [("p", "<3f4"), ("normal", "3i1"), ("shoe", "i1")]).reshape(count, nv)
    if triangles.max() >= nv or not np.all(np.isfinite(vertices["p"])):
        raise ValueError("Некорректный экспорт P35H")
    # Сантиметры от нижней кромки. Поверхность FloorProbe из Ground.inl.
    shoe = vertices["shoe"][0].astype(bool)
    x, z = vertices["p"][:, shoe, :2].transpose(2, 0, 1)
    levels = np.where(x > 0., 8. + .125*(x-10.), 0.)
    depth = np.maximum(0., (levels-z).max(axis=1))
    points = np.concatenate([vertices["p"], vertices["normal"].astype("f")/127], axis=2)
    points[:, :, (2, 5)] *= -1
    lowest = vertices["p"][:, shoe, :2][np.arange(count), (levels-z).argmax(axis=1)]
    return triangles, points, depth, lowest


def panel(stream, mesh, i, other):
    # Moment читает треугольники без индексов. Повторно используем
    # его разрез 12 пикселей/см и тот же аналитический профиль ступени.
    triangles, points, depth, lowest = mesh
    stream.seek(0)
    points[i][triangles].tofile(stream)
    stream.truncate()
    stream.seek(0)
    view = Moment.render(stream)
    if not other:
        return view.crop((0, 0, 600, Moment.H))
    # Сверху обе подошвы. Снизу тот же разрез крупнее с кромкой посередине.
    detail = view.crop((360, 276, 840, 444)).resize((600, 210), Image.Resampling.LANCZOS)
    tile = Image.new("RGB", (600, 446), Moment.BACKGROUND)
    tile.paste(view.resize((600, 232), Image.Resampling.LANCZOS))
    tile.paste(detail, (0, 236))
    if depth[i] > .05:
        x, z = lowest[i]
        u, v = 300+15*x, 236+(Moment.H-48-276)*1.25-15*z
        if 8 <= u < 592 and 244 <= v < 438:
            pen = ImageDraw.Draw(tile)
            pen.ellipse((u-7, v-7, u+7, v+7), outline="#fff9e7", width=2)
    return tile


def frame(stream, pair, i, other, still=False, reveal=False, diagonal=False):
    result = Image.new("RGB", (1206, 616 if other else 524), Moment.BACKGROUND)
    draw = ImageDraw.Draw(result)
    text = Moment.caption
    title = "Поворот у противоположной кромки" if other else "Отмена встречи на ступени"
    if reveal:
        title = "Появление на ступени"
    if diagonal:
        title = "Первый шаг у бордюра под углом 45°"
    text(draw, 18, 26, "Утюг    /    "+title, 23, "#f1e3c2", True)
    timing = f"Такт {19+i} из 48" if other else f"Такт {10+i} из 24"
    if reveal:
        timing = "Первый кадр после ShowForShot"
    if diagonal:
        timing = "75 мс после старта"
    timing += "   ·   120 Гц"
    if not still:
        timing += "   ·   Замедлено в 20 раз" if other else "   ·   Замедлено в 60 раз"
    text(draw, 1188, 26, timing, 18, align="rm")
    for n, mesh in enumerate(pair):
        x = n*606
        accent = ("#ffaf91", "#83e6c3")[n]
        text(draw, x+18, 72, ("До", "После")[n], 21, accent, True)
        amount = f"{mesh[2][i]:.2f}".replace(".", ",")
        measure = "Заглубление по вертикали" if other else "Глубина под поверхностью"
        text(draw, x+582, 72, f"{measure}    {amount} см", 18, align="rm")
        result.paste(panel(stream, mesh, i, other), (x, 95))
    guide = "Жёлтая линия показывает рельеф. Оранжевым выделена часть обуви под ним."
    if other:
        guide += " Кружок отмечает самую глубокую точку."
    text(draw, 18, result.height-47, guide, 18)
    note = "Условный свет   ·   Сетка 5 см"
    if other:
        note += "   ·   Внизу кромка увеличена в 2,5 раза"
    text(draw, 18, result.height-19, note, 16, "#b9d0e4")
    source = "StepSweep" if diagonal else "StepEdge" if other else "FaceStage"
    text(draw, 1188, result.height-19, source+"   /   Вершины P35H из C++   /   Вне UE", 16, "#b9d0e4", align="rm")
    return result


def compare(args):
    other = args.other_side
    first_step, count = (9, 1) if args.diagonal else (0, 1) if args.reveal else (19, 30) if other else (10, 7)
    pair = (load(args.before, count), load(args.after, count))
    if not np.array_equal(pair[0][0], pair[1][0]):
        raise ValueError("Индексы P35H расходятся")
    for i, (before, after) in enumerate(zip(pair[0][2], pair[1][2], strict=True), first_step):
        print(f"{i},{before:.4f},{after:.4f}", flush=True)
    Moment.W, Moment.H = (1200, 464) if other else (600 if args.reveal or args.diagonal else 816, 354)
    with TemporaryFile(dir=args.out.parent) as stream:
        if args.out.suffix.lower() in (".jpg", ".jpeg"):
            peak = int(np.argmax(pair[0][2]))
            frame(stream, pair, peak, other, True, args.reveal, args.diagonal).save(args.out, quality=90, optimize=True)
            return
        first = frame(stream, pair, 0, other)
        command = ["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                   "-video_size", f"{first.width}x{first.height}", "-framerate", "6" if other else "2", "-i", "pipe:0",
                   "-an", "-vf", "fps=24", "-pix_fmt", "yuv420p", "-c:v", "libx264", "-threads", "2",
                   "-crf", "22" if other else "19", "-movflags", "+faststart", args.out]
        with subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
            encoder.stdin.write(first.tobytes())
            for i in range(1, len(pair[0][2])):
                encoder.stdin.write(frame(stream, pair, i, other).tobytes())
        if encoder.returncode:
            raise subprocess.CalledProcessError(encoder.returncode, command)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("before", "after", "out"):
        parser.add_argument(key, type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--other-side", action="store_true", help="StepEdge, такты 19–48 на второй стороне")
    mode.add_argument("--reveal", action="store_true", help="FaceStage, первый кадр ShowForShot")
    mode.add_argument("--diagonal", action="store_true", help="StepSweep, кромка +45°, такт 9")
    options = parser.parse_args()
    if (options.reveal or options.diagonal) and options.out.suffix.lower() not in (".jpg", ".jpeg"):
        parser.error("Для одного кадра нужен файл JPEG")
    compare(options)
