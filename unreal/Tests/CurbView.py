"""Ступенька при отмене встречи. Из unreal/ с NumPy, Pillow, FFmpeg.
Собрать FaceStage с FLAGS="-O1 -pipe -DP35_CURB_VIEW" и P35_CURB_MESH=new.bin.
Повторить с PosadkaPlant.h из feba4d3 в каталоге стенда, добавив к FLAGS
-DP35_CURB_BASELINE и указав P35_CURB_MESH=old.bin. Исходники героя одинаковы.
python3 -B Tests/CurbView.py old.bin new.bin Step.mp4
Для одного кадра с максимальным проникновением укажите Step.jpg.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryFile

import numpy as np
from PIL import Image, ImageDraw
from FaceStage import Moment


def load(path):
    with path.open("rb") as src:
        nv, ni = np.fromfile(src, "<u4", 2)
        triangles = np.fromfile(src, "<u2", ni).reshape(-1, 3)
        vertices = np.fromfile(src, [("p", "<3f4"), ("normal", "3i1"), ("shoe", "i1")]).reshape(7, nv)
    if triangles.max() >= nv or not np.all(np.isfinite(vertices["p"])):
        raise ValueError("Некорректный экспорт FaceStage")
    # Сантиметры от нижней кромки. Поверхность FloorProbe из Ground.inl.
    shoe = vertices["shoe"][0].astype(bool)
    x, z = vertices["p"][:, shoe, :2].transpose(2, 0, 1)
    levels = np.where(x > 0., 8. + .125*(x-10.), 0.)
    depth = np.maximum(0., (levels-z).max(axis=1))
    points = np.concatenate([vertices["p"], vertices["normal"].astype("f")/127], axis=2)
    points[:, :, (2, 5)] *= -1
    return triangles, points, depth


def panel(stream, mesh, i):
    # Moment читает треугольники без индексов. Повторно используем
    # его разрез 12 пикселей/см и тот же аналитический профиль ступени.
    triangles, points, _ = mesh
    stream.seek(0)
    points[i][triangles].tofile(stream)
    stream.truncate()
    stream.seek(0)
    return Moment.render(stream).crop((0, 0, 600, Moment.H))


def frame(stream, pair, i, still=False):
    result = Image.new("RGB", (1206, Moment.H+170), Moment.BACKGROUND)
    draw = ImageDraw.Draw(result)
    text = Moment.caption
    text(draw, 18, 26, "Утюг    /    Отмена встречи на ступени", 23, "#f1e3c2", True)
    timing = f"Такт {10+i} из 24   ·   120 Гц"
    if not still:
        timing += "   ·   Замедлено в 60 раз"
    text(draw, 1188, 26, timing, 18, align="rm")
    for n, mesh in enumerate(pair):
        x = n*606
        accent = ("#ffaf91", "#83e6c3")[n]
        text(draw, x+18, 72, ("До", "После")[n], 21, accent, True)
        amount = f"{mesh[2][i]:.2f}".replace(".", ",")
        text(draw, x+582, 72, f"Глубина под поверхностью    {amount} см", 18, align="rm")
        result.paste(panel(stream, mesh, i), (x, 95))
    text(draw, 18, result.height-47, "Жёлтая линия показывает рельеф. Оранжевым выделена часть обуви под ним.", 18)
    text(draw, 18, result.height-19, "Условный свет   ·   Сетка 5 см", 16, "#b9d0e4")
    text(draw, 1188, result.height-19, "FaceStage   /   Вершины P35H из C++   /   Вне UE", 16, "#b9d0e4", align="rm")
    return result


def compare(args):
    pair = (load(args.before), load(args.after))
    if not np.array_equal(pair[0][0], pair[1][0]):
        raise ValueError("Индексы P35H расходятся")
    for i, (before, after) in enumerate(zip(pair[0][2], pair[1][2], strict=True), 10):
        print(f"{i},{before:.4f},{after:.4f}", flush=True)
    Moment.W = 816
    with TemporaryFile(dir=args.out.parent) as stream:
        if args.out.suffix.lower() in (".jpg", ".jpeg"):
            frame(stream, pair, int(np.argmax(pair[0][2])), True).save(args.out, quality=90, optimize=True)
            return
        command = ["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                   "-video_size", f"1206x{Moment.H+170}", "-framerate", "2", "-i", "pipe:0",
                   "-an", "-vf", "fps=24", "-pix_fmt", "yuv420p", "-c:v", "libx264", "-threads", "2",
                   "-crf", "19", "-movflags", "+faststart", args.out]
        with subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
            for i in range(7):
                encoder.stdin.write(frame(stream, pair, i).tobytes())
        if encoder.returncode:
            raise subprocess.CalledProcessError(encoder.returncode, command)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("before", "after", "out"):
        parser.add_argument(key, type=Path)
    compare(parser.parse_args())
