"""№53. Вне UE, Cycles 4.3 и P35M, материалы MI_1 и покрытия мира.

Из unreal/ после BankYardRoad.py и сборки Tests/BankYardSet.cpp:
    "$out/BankYardSet" "$out/repair-grid.csv" "$out/Works.p35"
    PYTHONPATH=../tools/unreal "$BPY" Tests/BankYardWorldView.py Content/PosadkaData "$out"
BPY указывает на Python с bpy и NumPy, python3 в PATH содержит Pillow.
"""
import json
import struct
import subprocess
import sys
from pathlib import Path


def caption(folder):
    from PIL import Image, ImageDraw, ImageFont
    with Image.open(folder/"works.png") as frame:
        w, h = frame.size
        canv = Image.new("RGB", (w, h+54), "#0b1720")
        canv.paste(frame)
    draw = ImageDraw.Draw(canv)
    font = ImageFont.truetype("DejaVuSans-Bold.ttf", 18)
    sub = ImageFont.truetype("DejaVuSans.ttf", 16)
    draw.text((19, h+27), "№53    /    Низко пошёл", "#80e5c5", font, anchor="lm")
    draw.text((w-19, h+27), "Сетка и грунт P35M    ·    Blender Cycles    ·    Вне UE", "#fffaf1", sub, anchor="rm")
    output = folder/"BankYard.jpg"
    for quality in range(94, 64, -3):
        canv.save(output, quality=quality, optimize=True)
        if output.stat().st_size < 190000:
            print(output, output.stat().st_size)
            return
    raise ValueError("JPEG больше 190 КБ")


def frame(data, folder):
    import bpy
    import numpy as np
    from mathutils import Matrix
    from preview import Reader, VERTEX, lighting, op, point

    # Та же точка, что у BankYardRoad.py. Загружаем покрытие без изменения вершин,
    # координат материалов, ответственных за колеи, и нормалей.
    center = point((-21600., -13200., 0.))
    orientation = Matrix.Rotation(-np.pi/2, 3, "Z")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    reader = Reader(data)
    reader.place(str(folder/"Works"), center, -np.pi/2)
    world = json.loads((data/"runtime/world.json").read_bytes())
    # Грунт у стыка перекрывается, землю под настилом даёт соседняя плитка.
    for key in ("city_12", "city_15", "city_14"):
        tile = next(t for t in world["tiles"] if t["mesh"] == key)
        sections = []
        with (data/"meshes"/(key+".p35")).open("rb") as src:
            magic, version, count = struct.unpack("<4sII", src.read(12))
            assert magic == b"P35M" and version == 1
            for _ in range(count):
                header = src.read(12)
                material, nv, ni = struct.unpack("<3I", header)
                block = src.read(nv*VERTEX.itemsize+ni*4)
                if material in (63, 75, 78):
                    sections.append(header+block)
        floor = folder/(key+"-surface.p35")
        floor.write_bytes(struct.pack("<4sII", magic, version, len(sections))+b"".join(sections))
        reader.place(str(floor.with_suffix("")), point(tile["center"]))
    scene.render.engine = "CYCLES"
    scene.render.resolution_x, scene.render.resolution_y = 1104, 621
    scene.render.resolution_percentage = 100
    scene.render.threads_mode, scene.render.threads = "FIXED", 3
    scene.cycles.seed, scene.cycles.samples, scene.cycles.max_bounces = 35, 10, 3
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.view_settings.exposure = -.35
    lighting(scene, True, center, orientation)
    cam = scene.camera = op("Camera", bpy.data.cameras.new("Yard"))
    cam.data.sensor_fit = "HORIZONTAL"
    cam.data.lens = 23.85
    cam.location = center + orientation @ point((-985., -167., 562.))
    aim = center + orientation @ point((-180., 75., 71.))
    cam.rotation_euler = (aim-cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(folder/"works.png")
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    out = Path(sys.argv[2]).resolve()
    if sys.argv[1] == "--caption":
        caption(out)
    else:
        frame(Path(sys.argv[1]), out)
        subprocess.run(["python3", "-B", __file__, "--caption", str(out)], check=True)
