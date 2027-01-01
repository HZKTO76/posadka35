"""Ортографический разрез теста MomentFeet. Вызывать через Moment.sh."""
import csv
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

W, H, SS = 536, 354, 2
BACKGROUND = "#101a26"
LABEL = "#dce9f1"


def render(path):
    # Вид спереди. Точка наблюдения и масштаб для обеих ревизий одинаковы.
    tri = np.fromfile(path, dtype="<f4").reshape(-1, 3, 6)
    assert np.isfinite(tri).all() and len(tri) > 0
    yy, xx = np.mgrid[:H*SS, :W*SS].astype(np.float32)
    x = (xx/SS - W/2) / 12.
    y = (H-48 - yy/SS) / 12.
    # Та же поверхность, что в FloorProbe из Ground.inl, в сантиметрах.
    surface = np.where(x > 0., 8. + .125*(x-10.), 0.)
    floor = y < surface
    rgb = np.empty((*x.shape, 3), dtype=np.float32)
    rgb[:] = (26., 39., 54.)
    rgb[floor] = (51., 64., 76.)
    rgb[(x % 5. < .06) | (y % 5. < .06)] += 10.
    depth = np.full_like(x, -np.inf)

    # Буфер глубины и интерполяция нормалей. Условное освещение только
    # для чтения силуэта. Материал и свет UE здесь не воспроизводятся.
    tri[:, :, 0] = (W/2 + tri[:, :, 0]*12.)*SS
    tri[:, :, 1] = (H-48 - tri[:, :, 1]*12.)*SS
    for a, b, c in tri:
        left, top = np.maximum(np.floor(np.minimum(np.minimum(a, b), c)[:2]), 0).astype(int)
        right, bottom = np.minimum(np.ceil(np.maximum(np.maximum(a, b), c)[:2])+1,
                                   (W*SS, H*SS)).astype(int)
        if left >= right or top >= bottom:
            continue
        bb, cc = b-a, c-a
        den = bb[0]*cc[1] - cc[0]*bb[1]
        if abs(den) < 1e-6:
            continue
        box = np.s_[top:bottom, left:right]
        dx, dy = xx[box]-a[0], yy[box]-a[1]
        u, v = (cc[1]*dx-cc[0]*dy)/den, (bb[0]*dy-bb[1]*dx)/den
        z = a[2]+u*bb[2]+v*cc[2]
        draw = (u >= 0.) & (v >= 0.) & (u+v <= 1.) & (z > depth[box])
        if not draw.any():
            continue
        depth[box][draw] = z[draw]
        n = a[3:] + u[draw, None]*bb[3:] + v[draw, None]*cc[3:]
        light = np.clip(n @ (-.45, .65, .61), 0., 1.)
        tone = (.44 + .56*light)[:, None]
        rgb[box][draw] = tone*(185., 206., 223.)

    buried = floor & np.isfinite(depth)
    rgb[buried] = 0.40*rgb[buried]+(154., 38., 4.)
    rgb[(np.abs(y-surface)<.07) | ((np.abs(x)<.07) & (y>=0.) & (y<6.75))] = (255, 203, 114)
    return Image.fromarray(np.clip(rgb, 0, 255).astype("uint8")).resize((W, H), Image.Resampling.LANCZOS)


def caption(draw, x, y, text, size, color=LABEL, bold=False, align="lm"):
    font = ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf", size)
    draw.text((x, y), text, font=font, fill=color, anchor=align)


def comparison(root):
    result = Image.new("RGB", (2*W+6, H+180), BACKGROUND)
    draw = ImageDraw.Draw(result)
    caption(draw, 16, 27, "Царёв   /   Смена героя у бордюра", 24, "#ffd18b", True)
    caption(draw, result.width-16, 27, "Проверка опоры   ·   60 Гц   ·   C++ · вне UE", 18, align="rm")
    for i, name in enumerate(("before", "after")):
        with (root/f"{name}.csv").open(encoding="utf8") as stream:
            rows = list(csv.DictReader(stream))
        assert len(rows) == 12
        row, = [r for r in rows if (r["actor"], r["hz"], r["beat"]) == ("Tsarev", "60", "4")]
        val = f'{float(row["entry_cm"]):.2f}'.replace(".", ",")
        offset = i*(W+6)
        accent = ("#ff9472", "#80e6c8")[i]
        caption(draw, offset+16, 77, ("До", "После")[i], 21, accent, True)
        caption(draw, offset+W-16, 77, f"Перепад подошв   {val} см", 19, align="rm")
        result.paste(render(root/f"{name}.bin"), (offset, 103))
    caption(draw, 16, H+128, "Первый кадр жеста. Одна клетка — 5 см. Жёлтая линия повторяет рельеф стенда.", 18)
    caption(draw, 16, H+157, "Оранжевым отмечена часть обуви под поверхностью.", 18, "#ffab8a")
    caption(draw, result.width-16, H+157, "FaceStage   /   P35H", 16, "#aabccc", align="rm")
    result.save(root/"Moment.jpg", quality=89, optimize=True, subsampling=0)


if __name__ == "__main__":
    comparison(Path(sys.argv[1]))
