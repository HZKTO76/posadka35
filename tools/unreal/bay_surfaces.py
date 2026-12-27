"""Пересобрать маски гаража после RestoreData.ps1: python tools/unreal/bay_surfaces.py.

Нужны NumPy и Pillow. Только для автора карт, при импорте UE читает готовые PNG.
Размеры, каналы и ориентация UV0 заданы в WORKSHOP (make_materials.py).
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

CONTENT = Path(__file__).resolve().parents[2] / "unreal" / "Content"
TEXTURES = CONTENT / "PosadkaData" / "textures"
OUT = CONTENT / "Python" / "Workshop"


def ramp(a, b, v):
    t = np.clip((v-a)/(b-a), 0, 1)
    return t*t*(3-2*t)


def save(name, *channels):
    data = np.stack(channels, axis=-1)
    if not np.isfinite(data).all():
        raise ValueError(name)
    Image.fromarray(np.clip(data*255+.5, 0, 255).astype('uint8')).convert('RGBA').save(OUT / name)


def grain(rng, size, step, aspect=1):
    """Периодическая сетка для тайлов на стенах. Локальные следы только в R и G."""
    w, h = size
    sx, sy = step, step*aspect
    lattice = rng.standard_normal((h//sy, w//sx), dtype=np.float32)
    if sx == sy == 1:
        return lattice
    field = Image.fromarray(np.pad(lattice, 2, mode="wrap"))
    return np.asarray(field.resize((w, h), Image.Resampling.BICUBIC,
                                   box=(2, 2, 2+w//sx, 2+h//sy)))


def slab():
    rng = np.random.default_rng(3507)
    n = 2048
    # 20×20 м. UV0 двух треугольников пола: U справа налево, V от ворот к мотору.
    axis = (np.arange(n, dtype=np.float32)+.5)*(20/n)-10
    x, y = axis[:, None], -axis[None, :]
    grit = grain(rng, (n, n), 1)
    fleck = grain(rng, (n, n), 4)
    smear = grain(rng, (n, n), 16)
    bloom = grain(rng, (n, n), 64)
    cloud = .425 + .13*grain(rng, (n, n), 128) + .09*bloom + .077*smear + .05*fleck + .033*grit
    # Неоднородное цементное молочко и песок под стенами. Линии совпадают
    # со швами исходной t_26b9247442aa3b00, кромки местами выкрошены.
    dust = ramp(7.7, 9.5, np.maximum(abs(x), abs(y))+.18*bloom+.09*smear)
    joint = np.minimum(abs((x+6.86+2.05) % 4.1-2.05), abs((-y+9.58+2.05) % 4.1-2.05))
    lips = 1-ramp(.003, .034, joint+.006*fleck+.004*grit)
    finish = .61 + .12*dust + .045*bloom + .04*smear + .024*fleck + .016*grit - .15*lips
    deposit = np.zeros((n, n), np.float32)

    # Следы двух заездов. Разные ширина колеи, кривизна и угол шашек.
    # Спроецировать расстояние поперёк кривой, чтобы колея не сужалась в повороте.
    for start, end, track, shift, strength in [(-9.5, -.36, .692, .02, 1.), (-8.7, .95, .728, -.22, .64)]:
        t = np.clip((x-start)/(end-start), 0, 1)
        line = (3.97+shift)*(1-t*t*(3-2*t)) + shift
        scale = np.sqrt(1+((3.97+shift)*6*t*(1-t)/(end-start))**2)
        travel = np.cumsum(scale, axis=0)*(20/n)
        for side in (-1, 1):
            d = (y-line)/scale - side*track
            reach = ramp(-7.65, -6.12, x)*(1-ramp(1.15, 1.64, x))
            # Полоса затухает перед стеллажом за роллетой. Соль и редкие следы протектора на запылённой плите.
            carry = (.73 + .19*smear + .17*bloom + .13*grit) * reach * strength
            rib = ramp(.002, .009, abs((d+.021) % .042-.021))
            cuts = ramp(.003, .013, abs((travel+.61*side*abs(d)) % .056-.028))
            tyre = (1-ramp(.073, .097, abs(d)+.003*grit)) * carry
            ink = np.maximum(0, tyre*(.108+.235*rib*cuts))
            deposit = np.maximum(deposit, ink)
            finish += .143*ink - .075*(1-ramp(.05, .34, abs(d)))*carry

    # Отвод талой воды на X от -2.49 до 2.01 при Y=-2.49.
    distance = np.hypot(np.maximum(abs(x+.24)-2.25, 0), y+2.49)
    seep = 1-ramp(.09, .34, distance+.09*smear+.025*fleck+.012*grit)
    deposit += seep*(.137+.052*bloom)
    finish -= seep*.14

    # Капли под картером, у двух верстаков, тележки, компрессора и домкрата.
    # Влажное пятно, впитывание в поры и мелкие брызги вокруг него.
    for cx, cy, r in [(1.22, -.12, .19), (1.56, .41, .066), (.37, -.46, .042),
                      (-.55, 8.48, .18), (-3.91, 8.62, .14), (8.47, 5.11, .1),
                      (8.96, -7.53, .16), (-5.17, -8.14, .08), (-.48, -2.07, .055),
                      (1.89, -1.24, .083), (2.32, -.87, .042)]:
        for i in range(26):
            dx, dy = rng.normal(size=2)*r*(.38 if i < 4 else 1.7)
            radius = r*rng.uniform(.45, 1.) if i < 4 else rng.uniform(.004, .024)
            xi = np.where(abs(axis-cx-dx) < radius*2.3)[0]
            yi = np.where(abs(-axis-cy-dy) < radius*2.3)[0]
            box = np.ix_(xi, yi)
            d = np.hypot(x[xi]-cx-dx, y[:, yi]-cy-dy)/radius
            rim = d+.24*fleck[box]+.13*grit[box]+.16*smear[box]
            wet = 1-ramp(.58, 1.1, rim)
            halo = 1-ramp(.65, 1.8, rim)
            deposit[box] = np.maximum(deposit[box], (.36*wet+.14*halo)*rng.uniform(.71, 1.))
            finish[box] = np.minimum(finish[box], .69-.32*wet-.09*halo)

    save("g_concrete.png", np.clip(finish, .31, .88), deposit, cloud)


def steel():
    """Цветовой атлас P35M содержит двери, рольставни, ящики и коробку."""
    rng = np.random.default_rng(3511)
    size = (512, 256)
    source = Image.open(TEXTURES / 't_60cbf8be7e75f34f.png').convert('RGB').resize(size)
    red, green, blue = np.asarray(source, dtype=np.float32).transpose(2, 0, 1)
    value = np.asarray(source.convert('L'), dtype=np.float32)
    mean = np.asarray(source.convert('L').filter(ImageFilter.GaussianBlur(1.2)), dtype=np.float32)
    y, x = np.indices(value.shape, dtype=np.float32)
    grainy = grain(rng, size, 1)
    uneven = grain(rng, size, 16)
    streaks = grain(rng, size, 2, 16)

    # Контраст царапин относительно той же эмали вокруг. Красная эмаль
    # имеет избыток R, в сколах открывается светлый нейтральный металл.
    door = x < 224
    carton = (x >= 224) & (x < 280) & (y >= 200)
    enamel = ((x >= 112) & door) | ((x >= 280) & (y >= 200) & (y < 228))
    oxide = ramp(7, 29, red-green) * np.where(enamel, ramp(4, 16, green-blue), 1)
    chip = ramp(3, 22, value-mean) * (1-oxide)
    dent = ramp(3, 18, mean-value)
    wet = ramp(.15, 2.3, streaks+.37*uneven)*(1-ramp(16, 134, y))
    chalk = ramp(139, 245, y+uneven*11)
    wear = np.exp(-((x % 112-100)/13)**2-((y-124)/18)**2)*door
    height = .5+.009*grainy+.01*uneven-.105*oxide-.047*chip-.18*dent
    rough = .535+.036*grainy+.04*uneven+.12*chalk-.099*wet-.119*wear+.26*oxide-.16*chip
    metal = .075+.76*chip+.08*wear-.064*oxide
    save("g_steel.png", np.where(carton, .5+.01*grainy, height),
         np.where(carton, .92, rough), np.where(carton, 0, metal))


if __name__ == "__main__":
    slab()
    steel()
