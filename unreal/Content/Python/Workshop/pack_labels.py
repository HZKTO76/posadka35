"""Draw the original workshop packaging and switch plates. Pillow, DejaVu Sans."""
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw, ImageFont

INK, PAPER, GOLD, RED, BLUE = "#232838", "#eee7cd", "#ecac33", "#bd382e", "#195789"
PRODUCTS = {
    0: (RED, "М-8В", "МАСЛО МОТОРНОЕ", "5 л"),
    1: (BLUE, "646", "РАСТВОРИТЕЛЬ", "3 л"),
    4: ("#994529", "ГФ-021", "ГРУНТ ПО МЕТАЛЛУ", "2,8 кг"),
    5: ("#1e716a", "ПФ-115", "ЭМАЛЬ АЛКИДНАЯ", "2,5 кг"),
    6: (RED, "10W-40", "ПОЛУСИНТЕТИКА", "4 л"),
    7: (BLUE, "5W-30", "СИНТЕТИКА", "4 л"),
    8: ("#b1731c", "80W-90", "ТРАНСМИССИОННОЕ", "4 л"),
    9: ("#244676", "СМАЗКА", "ПРОНИКАЮЩАЯ", "400 мл"),
    10: ("#aa631d", "АНТИКОР", "ДЛЯ ДНИЩА", "500 мл"),
    11: (RED, "ОЧИСТИТЕЛЬ", "ТОРМОЗОВ", "500 мл"),
}


def plate(cell):
    rng = Random(3512 + cell)
    canvas = Image.new("RGB", (512, 512), PAPER)
    p = ImageDraw.Draw(canvas)
    line, box, poly = p.line, p.rectangle, p.polygon

    def text(x, y, w, h, title, color=INK, style="-Bold"):
        font = ImageFont.truetype(f"DejaVuSans{style}.ttf", 112)
        a, b, c, d = font.getbbox(title)
        shape = Image.new("L", (c-a, d-b))
        ImageDraw.Draw(shape).text((-a, -b), title, 255, font=font)
        canvas.paste(color, (x, y, x+w, y+h), shape.resize((w, h), Image.Resampling.LANCZOS))

    def bars(x, y, w, h):
        end = x + w
        while x < end - 7:
            t = rng.choice((2, 2, 3, 5, 7))
            box((x, y, x+t, y+h), INK)
            x += t + rng.randint(3, 6)

    if cell in PRODUCTS:
        color, code, kind, size = PRODUCTS[cell]
        box((0, 0, 511, 356), color)
        poly([(0, 0), (511, 0), (511, 73), (0, 155)], INK)
        for k in range(3):
            x = 38 + k*28
            poly([(x, 108), (x+20, 108), (x+53, 41), (x+33, 41)], GOLD if k == 2 else PAPER)
        text(158, 37, 195, 49, "СЕВЕР", PAPER, "-BoldOblique")
        text(382, 35, 80, 35, "35", GOLD, "-BoldOblique")
        line((0, 160, 512, 78), GOLD, 7)
        text(40, 179, 426, 83, code, PAPER, "-BoldOblique")
        text(48, 292, 405, 27, kind, PAPER)
        box((0, 348, 511, 361), INK)
        bars(39, 390, 155, 57)
        text(39, 454, 155, 15, f"4 600351 0267{cell:02}", INK, "")
        text(221, 393, 92, 24, "ПАРТИЯ")
        text(220, 434, 98, 25, f"35-0{cell:02}")
        text(350, 397, 124, 55, size, color)
    elif cell == 2:
        box((24, 24, 488, 488), outline=INK, width=5)
        box((24, 24, 488, 127), INK)
        text(47, 50, 415, 54, "СКЛАД  ·  ХАРОВСК", PAPER)
        text(50, 164, 311, 38, "ОПОРА СТОЙКИ")
        text(50, 228, 415, 52, "2108-2902820")
        line((25, 310, 481, 310), INK, 3)
        bars(53, 342, 263, 77)
        text(55, 431, 249, 29, "А35   11   08476")
        text(348, 367, 107, 43, "2 шт")
    elif cell == 3:
        box((0, 0, 511, 511), "#b49267")
        for x in (37, 262):
            box((x, 32, x+207, 240), outline=INK, width=8)
        p.pieslice((60, 92, 220, 183), 180, 360, INK)
        line((140, 125, 140, 205, 112, 205, 112, 190), INK, 10)
        for x in (89, 131, 173, 206):
            line((x, 56, x-9, 80), INK, 7)
        poly([(308, 70), (419, 70), (397, 138), (367, 155), (331, 136)], INK)
        line((365, 130, 365, 200), INK, 14)
        line((317, 201, 413, 201), INK, 13)
        for x in (93, 204):
            poly([(x-41, 343), (x, 280), (x+41, 343)], INK)
            line((x, 332, x, 448), INK, 22)
        line((44, 454, 251, 454), INK, 13)
        text(282, 331, 178, 67, "ВЕРХ")
    elif cell == 12:
        box((0, 0, 511, 511), "#f6c22f")
        poly([(30, 470), (255, 27), (483, 470)], INK)
        poly([(81, 440), (255, 90), (431, 440)], "#f6c22f")
        poly([(251, 164), (303, 164), (239, 281), (332, 248), (243, 405),
              (266, 314), (182, 348)], INK)
    elif cell == 13:
        box((0, 0, 511, 511), BLUE)
        box((27, 35, 485, 477), outline=PAPER, width=8)
        text(80, 111, 348, 305, "ЩО-1", PAPER)
    elif cell == 14:
        text(45, 106, 422, 300, "220 В")
    else:
        box((0, 0, 511, 511), INK)
        text(48, 59, 410, 79, "ХАРОВСК", PAPER, "-BoldOblique")
        text(49, 165, 400, 190, "35", GOLD, "-BoldOblique")
        text(50, 389, 411, 64, "Б П А Н", PAPER)
    # Небольшие вытертые точки в слое краски.
    for _ in range(1350):
        x, y = rng.randrange(512), rng.randrange(512)
        r = rng.randint(1, 3)
        tone = tuple(int(v*.8 + rng.randint(4, 38)) for v in canvas.getpixel((x, y)))
        line((x, y, x+r, y), tone, rng.choice((1, 1, 2)))
    return canvas.resize((256, 256), Image.Resampling.LANCZOS)


if __name__ == "__main__":
    atlas = Image.new("RGBA", (1024, 1024))
    for i in range(16):
        atlas.paste(plate(i), (256*(i % 4), 256*(i // 4)))
    atlas.save(Path(__file__).with_name("g_labels.png"), optimize=True)
