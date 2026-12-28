"""Рендер каталога из секций P35M после подготовки колёс. Нужен Blender 4.3+.

python unreal/Tests/RimCards.py <папка P35M> [ещё папки]
Экспортёры из Tests — RimHub (s2), WheelTrim (stock-only), MatizRim, NivaRim.
Атлас поставляется готовым. Редактор Unreal и игра не запускают Blender.
"""
import argparse
import math
from pathlib import Path
import sys
import tempfile

import numpy as np

PROJECT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT.parent / "tools/unreal"))
from preview import Reader, Vector, bpy, op
from garage_rims import fit, materials

# Нумерация RimGallery::Tile. Сравниваем форму в нейтральной эмали.
STOCK = [
    "steel_rim2", "alloy_rim0", "m150_rim2", "tico_rim2", "lanos_rim2",
    "samara_rim2", "niva_rim2", "vaz2112_rim2", "m150_rim0",
]
TILE = 256


def studio(samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 5
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 5
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = TILE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.world = bpy.data.worlds.new("Циклорама")
    scene.world.color = (.32, .37, .45)
    camera = op("Портрет", bpy.data.cameras.new("Каталог"))
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = .48
    camera.location = (0, -1.7, .10)
    camera.rotation_euler = (-camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = camera
    for position, w, h, power, color in (
            ((-.66, -.85, .77), .38, 1.1, 33, (1., .95, .88)),
            ((.68, -.48, .18), .24, .86, 20, (.80, .91, 1.)),
            ((0., -.46, -.61), .84, .14, 8, (.77, .87, 1.)),
            ((-.38, .32, .62), .8, .27, 34, (1., .95, .83))):
        lamp = op("Блик", bpy.data.lights.new("Лента", "AREA"))
        lamp.location = position
        lamp.rotation_euler = (-lamp.location).to_track_quat("-Z", "Y").to_euler()
        lamp.data.shape = "RECTANGLE"
        lamp.data.size, lamp.data.size_y = w, h
        lamp.data.energy, lamp.data.color = power, color
    return scene


def render(args):
    keys = [f"mod_rims_{i}_s2_r" for i in range(23)] + [f"stock_{tag}_r" for tag in STOCK]
    files = {key: next((d / key for d in args.meshes if (d / (key + ".p35")).is_file()), None)
             for key in keys}
    if missing := [key for key, path in files.items() if not path]:
        raise FileNotFoundError(", ".join(missing))

    scene = studio(args.samples)
    reader = Reader(PROJECT / "Content/PosadkaData")
    cells = np.zeros((4*TILE, 8*TILE, 4), dtype=np.float32)
    with tempfile.TemporaryDirectory() as folder:
        scene.render.filepath = str(Path(folder) / "rim.png")
        for i, (key, path) in enumerate(files.items()):
            obj = reader.place(str(path.resolve()), (0, 0, 0), math.radians(16))
            if key.startswith("stock_"):
                paints = materials(reader, [(0xb7bbbc, -1, -1, -1)]*2, "alloy" not in key)
                fit(obj, reader, 0, paints, tyre=False)
            # Сохраняем ширину бочки и вылет. Центрируем по глубине всей бочки.
            radius = max(v.co.z for v in obj.data.vertices)
            obj.scale = (.207/radius,)*3
            middle = .5*(min(v.co.y for v in obj.data.vertices)+max(v.co.y for v in obj.data.vertices))
            obj.location = -(obj.rotation_euler.to_matrix() @ Vector((0., middle*obj.scale.y, 0.)))
            bpy.ops.render.render(write_still=True)
            tile = bpy.data.images.load(scene.render.filepath)
            y, x = (3-i//8)*TILE, i%8*TILE
            rgba = np.empty(TILE*TILE*4, dtype=np.float32)
            tile.pixels.foreach_get(rgba)
            cell = rgba.reshape(TILE, TILE, 4)
            if cell[:, :, 3].mean() < .17 or cell[[0, -1], :, 3].any() or cell[:, [0, -1], 3].any():
                raise ValueError(f"{key} — проверьте кадрирование {cell[:, :, 3].mean()}")
            cells[y:y+TILE, x:x+TILE] = cell
            bpy.data.images.remove(tile)
            bpy.data.objects.remove(obj, do_unlink=True)
    sheet = bpy.data.images.new("Каталог", 8*TILE, 4*TILE, alpha=True)
    sheet.pixels.foreach_set(cells.ravel())
    sheet.filepath_raw = str(args.output.resolve())
    sheet.file_format = "PNG"
    sheet.save()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("meshes", type=Path, nargs="+")
    parser.add_argument("--samples", type=int, default=12)
    parser.add_argument("--output", type=Path, default=PROJECT / "Content/Python/Workshop/t_rimcards.png")
    render(parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else None))
