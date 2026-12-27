"""Сборка восьми карт мастерской из исходных PNG Poly Haven. См. SCANS.md."""
import argparse
import hashlib
from pathlib import Path
from urllib.request import urlopen

from PIL import Image


OUT = Path(__file__).resolve().parent
CDN = "https://dl.polyhaven.org/file/ph-assets/Textures/png"
# Материал, исходный фрагмент, размер в K и SHA-256 исходников diff, nor_gl, rough.
SCANS = (
    ("g_slab", "concrete_floor_worn_001", 2,
     ("843aae212472d07be046382c4f9480cf68c630f7b3a897eab17a57370e88c608",
      "c300b26f84b094c04ee1d45db47b349561b03c6b371f2f6b85b95584f7f507c7",
      "47a220ba154ccff36123c998077d4b0740445af485a33ccd17ea180d89e5a6b5")),
    ("g_plaster", "painted_plaster_wall", 1,
     ("3a4516b94c7072b201c0423811d709ed955230114d9319888a9850ee64453d71",
      "dfc363188b3290091601337dc1041e491b3fee5becab82f21ea219b783f12e67",
      "b8a994488c9d868fb007340492fe654596d10d79c9cda27fe679965b056fdbe1")),
    ("g_brick", "worn_brick_wall", 1,
     ("f31457948be87f2dee74db7ed91e907eb17affef7005dbaa4217629ad6460078",
      "b6f97e445c01631e0dd0476781dc255208c70f650201a5276a8211add46b77b0",
      "774f62557fc9b191505b892f8685a72a64a3c343bb2766c4264376245f6ddf1d")),
    ("g_enamel", "rusty_metal_sheet", 1,
     ("b8e47f1d84acbe20119a351217d7a9d1139a21ea99a9fe0dd653880c9ee897ba",
      "ad8284e25754f109a46ab418f08a26f7ab8030f9c6cdf60d5b939f441a30b789",
      "86ad66e35ae81052886aacbb01a7c3eeb2fadcb906cc3e83805faf77b4182440")),
)


def read_map(cache, download, asset, kind, size, digest):
    path = cache / f"{asset}_{kind}_{size}k.png"
    if path.is_file():
        data = path.read_bytes()
    elif download:
        with urlopen(f"{CDN}/{size}k/{asset}/{path.name}", timeout=90) as response:
            data = response.read()
    else:
        raise FileNotFoundError(f"Нет {path}. Для загрузки добавьте --download.")
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Контрольная сумма {path.name} не совпадает с исходной.")
    if not path.is_file():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    with Image.open(path) as source:
        if source.size != (size * 1024, size * 1024):
            raise ValueError(f"Неверное разрешение {path.name}")
        if kind == "rough":
            # У одноканальных 16-битных PNG прямой convert('L') обрежет
            # все значения выше 255, материал станет полностью матовым.
            if source.mode.startswith("I"):
                return source.convert("I").point(lambda v: (v + 128) / 257).convert("L")
            return source.getchannel("R")
        return source.convert("RGB")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=OUT.parents[2] / "Saved" / "Scans")
    parser.add_argument("--download", action="store_true", help="Скачать недостающие исходники")
    parser.add_argument("--check", action="store_true", help="Сверить пиксели без перезаписи")
    args = parser.parse_args()
    for name, asset, size, hashes in SCANS:
        diffuse, normal, rough = (
            read_map(args.cache, args.download, asset, kind, size, digest)
            for kind, digest in zip(("diff", "nor_gl", "rough"), hashes)
        )
        packed = Image.merge("RGB", (normal.getchannel("R"), normal.getchannel("G"), rough))
        for filename, pixels in ((name, diffuse), (name + "_nr", packed)):
            path = OUT / (filename + ".png")
            if args.check:
                with Image.open(path) as existing:
                    if (existing.mode != "RGB" or existing.size != pixels.size
                            or existing.tobytes() != pixels.tobytes()):
                        raise ValueError(f"Не совпадает {path.name}")
            else:
                pixels.info.clear()  # Профили исходных каналов к упакованным данным неприменимы.
                pixels.save(path)
            print(f"{path.name}  {pixels.width} × {pixels.height}  {path.stat().st_size} B")


if __name__ == "__main__":
    main()
