"""Blender Cycles. Two actual P35M props and game cameras in studio light.
Run after Tests/StarletMarks.cpp with tools/unreal on PYTHONPATH.
"""
from pathlib import Path
import math
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from RiverView import render
from preview import point


def shot(data, folder, name):
    x, y, z, u, v, w, fov, px, py, pz, yaw, pitch = map(
        float, (folder / (name + ".txt")).read_text().split())
    obj, = render(data, None, [folder / (name + ".p35")], eye=(x, y, z),
                  target=(u, v, w), lens=18 / math.tan(math.radians(fov * .5)),
                  floor=76., samples=32, threads=5)
    obj.location = point((px, py, pz))
    obj.rotation_euler = (0., -math.radians(pitch), -math.radians(yaw))
    scene = bpy.context.scene
    scene.cycles.use_denoising = False
    scene.render.resolution_x, scene.render.resolution_y = 720, 302
    scene.render.filepath = str(folder / (name + ".jpg"))
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    source, output = map(Path, sys.argv[sys.argv.index("--") + 1:])
    for prop in ("statue", "disk"):
        shot(source.resolve(), output.resolve(), prop)
