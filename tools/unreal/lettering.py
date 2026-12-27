"""Монохромные трафареты для гаража UE. Запуск и лицензия в unreal/Fonts.md."""
import argparse
from pathlib import Path
import re
from struct import pack

from fontTools.ttLib import TTFont
from PIL import Image, ImageFilter, ImageFont, features

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "unreal/Content/PosadkaData/runtime"
CHARS = sorted(set(map(chr, range(32, 127))) | set(map(chr, range(1040, 1104))) |
               set("Ёё«»№–—…₽£€•°×±©®™“”‘’→←↑↓★✓♥∞ІіЇїЄєҐґЎў"))
EM = 288
# Порядок совпадает с PosadkaType::Label. Изменения касаются только растров.
# Источник, множитель ширины, утолщение штрихов, дополнительный наклон.
FACES = (
    ("noto/NotoSansDisplay-Bold", 1.06, 5, 0),
    ("noto/NotoSansDisplay-BoldItalic", .74, 4, .12),
    ("liberation/LiberationSerif-BoldItalic", 1., 0, 0),
    ("noto/NotoSansDisplay-Regular", 1., -3, 0),
    ("liberation/LiberationMono-Bold", 1., 0, 0),
    ("liberation/LiberationSans-Bold", 1., 0, 0),
)
FALLBACK = ("noto/NotoSans-Bold", "noto/NotoSansSymbols-Regular",
            "noto/NotoSansSymbols2-Regular", "noto/NotoSansMath-Regular")
RUNS = re.compile(rb"\x00+|\xff+|[^\x00\xff]+")


def encode(mask):
    # Полные и пустые участки без потерь, сглаженную кромку храним байт в байт.
    result = bytearray()
    for match in RUNS.finditer(mask):
        block = match.group()
        first = block[0]
        step = 128 if first == 0 else 64
        for pos in range(0, len(block), step):
            size = min(step, len(block) - pos)
            if first == 0:
                result.append(size - 1)
            elif first == 255:
                result.append(127 + size)
            else:
                result.append(191 + size)
                result.extend(block[pos:pos + size])
    return result


def glyph(font, char, advance, scale, stroke, shear):
    if char == " ":
        return pack("<HhhHHHI", 32, 0, 0, 0, 0, advance, 0)
    mask, (x, y) = font.getmask2(char, mode="L", anchor="ls", stroke_width=max(0, stroke),
                                stroke_filled=True)
    image = Image.frombytes("L", mask.size, bytes(mask))
    if stroke < 0:
        # Тонкая линия сохраняет внутренние просветы прописных букв.
        edge = -stroke
        pad = Image.new("L", (image.width + 2*edge, image.height + 2*edge))
        pad.paste(image, (edge, edge))
        image = pad.filter(ImageFilter.MinFilter(2*edge+1))
        x -= edge
        y -= edge
    if scale != 1. or shear:
        left = round(x*scale - shear*(y+image.height)) - 2
        width = round(image.width*scale + shear*image.height) + 4
        image = image.transform((width, image.height), Image.Transform.AFFINE,
                                (1/scale, shear/scale, (left + shear*y)/scale - x, 0, 1, 0),
                                Image.Resampling.BICUBIC)
        x = left
    box = image.getbbox()
    if not box:
        raise ValueError(f"Пустая маска U+{ord(char):04X}")
    image = image.crop(box)
    data = encode(image.tobytes())
    return pack("<HhhHHHI", ord(char), x+box[0], y+box[1], image.width,
                image.height, advance, len(data)) + data


def face(directory, name, scale, stroke, shear):
    fonts = []
    for path in (name, *FALLBACK):
        file = directory / (path + ".ttf")
        with TTFont(file) as tt:
            chars = set(tt.getBestCmap())
        fonts.append((ImageFont.truetype(str(file), EM), chars))
    base, cmap = fonts[0]
    own = [c for c in CHARS if ord(c) in cmap]
    lengths = {c: base.getlength(c) for c in own}
    masks = bytearray()
    for c in CHARS:
        font = next(font for font, codes in fonts if ord(c) in codes)
        step = round(scale*(font.getlength(c) + max(0, 2*stroke)))
        masks.extend(glyph(font, c, step, scale, stroke, shear))

    # Только парная поправка, без подмены соседних букв лигатурой.
    pairs = bytearray()
    if "Mono" not in name:
        for a in own:
            for b in own:
                width = base.getlength(a+b, features=["-liga", "-clig"])
                delta = round((width - lengths[a] - lengths[b])*scale)
                if delta:
                    pairs.extend(pack("<HHh", ord(a), ord(b), delta))
    print(name, len(masks), "bytes,", len(pairs)//6, "pairs", flush=True)
    return pack("<H", len(pairs)//6) + masks + pairs


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--fonts", type=Path, default=Path("/usr/share/fonts/truetype"))
    cli.add_argument("--out", type=Path, default=OUT)
    args = cli.parse_args()
    if not features.check_feature("raqm"):
        raise RuntimeError("Нужен Pillow с libraqm для кернинга кириллицы")
    data = bytearray(pack("<4sIII", b"P35L", 1, len(FACES), len(CHARS)))
    for style in FACES:
        data.extend(face(args.fonts, *style))
    if len(data) > 4*1024*1024:
        raise ValueError(f"Размер шрифта {len(data)} превышает бюджет")
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "Fonts.md").write_bytes((ROOT / "unreal/Fonts.md").read_bytes())
    (args.out / "fonts.p35font").write_bytes(data)
    print("P35L", len(CHARS), "glyphs per face,", len(data), "bytes")


if __name__ == "__main__":
    main()
