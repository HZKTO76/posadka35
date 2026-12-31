"""Студийное сравнение P35M на одном шасси №22 и №47. Вне UE."""
from pathlib import Path
import math
import sys

import bpy
from RiverView import render
from preview import point
from garage_materials import laminate


def take(data, folder, out, i, samples):
    names = "body glass door_l door_r wheel_l wheel_r wheel_l wheel_r".split()
    eye, target, lens, door = [
        ((-772, -834, 363), (0, 0, 125), 55, 0),
        ((762, -770, 380), (10, 0, 126), 53, 0),
        ((-605, 0, 160), (-177, 0, 129), 56, 98),
        ((-130, 435, 343), (46, 0, 224), 57, 0)
    ][i]
    if (folder/"mic.p35").exists():
        names.append("mic")
    objects = render(data, None, [folder/(n+".p35") for n in names],
                     eye, target, lens=lens, samples=samples)
    laminate(objects[1].data.materials[0], .19)
    for j, side in enumerate((-1, 1)):
        objects[2+j].location = point((-215, 76*side, 0))
        objects[2+j].rotation_euler.z = math.radians(side*door)
        for k in range(2):
            objects[4+k*2+j].location = point((115-k*230, 73*side, 37))
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 800, 492
    scene.render.filepath = str(out.resolve())
    bpy.ops.render.render(write_still=True)



def sequence(data, folder, samples):
    import csv
    from preview import op
    out = folder.parent
    frames = out / "frames"
    frames.mkdir(exist_ok=True)
    cues = list(csv.DictReader((out / "convoy-cuts.csv").open()))
    assert len(cues) == 960 and [int(r["tick"]) for r in cues] == list(range(960))
    names = "body glass door_l door_r wheel_l wheel_r wheel_l wheel_r mic".split()
    meshes = render(data, None, [folder / (name+".p35") for name in names],
                    (-778, -624, 284), (-52, 0, 134), 48, samples=samples)
    laminate(meshes[1].data.materials[0], .19)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 576, 240
    lamps = []
    for j, side in enumerate((-1, 1)):
        meshes[2+j].location = point((-215, 76*side, 0))
        for k in range(2):
            meshes[4+k*2+j].location = point((115-k*230, 73*side, 37))
        lamp = bpy.data.lights.new("Turn", "POINT")
        lamp.shadow_soft_size = .04
        lamp.color = (1., .25, .018)
        op(lamp.name, lamp).location = point((-221, 84.5*side, 116))
        lamps.append(lamp)
    # Два эпизода в студии. Камера контрольная, без игрового HUD.
    for i, r in enumerate(cues[::20]):
        for j, side in enumerate((-1, 1)):
            meshes[2+j].rotation_euler.z = math.radians(side*float(r["doors_deg"]))
            lamps[j].energy = float(r["hazard_lm"])/42
        meshes[-1].location = point((float(r["mic_x"]), 0, float(r["mic_z"])))
        meshes[-1].hide_render = not int(r["visible"])
        if i < 13:
            eye, target, lens = (-830-8*i, -810+12*i, 286), (0, 0, 129), 43
        elif i < 24:
            eye, target, lens = (-436, -186+i*1.5, 139), (-214, -64, 114), 69
        elif i < 30:
            eye, target, lens = (-734+8*(i-24), 0, 142), (-191, 0, 127), 48
        elif i < 33:
            eye, target, lens = (-311, 12, 158), (-185, 0, 135), 66
        elif i < 38:
            eye, target, lens = (-109+3*(i-33), -356, 295), (56, -61, 244), 69
        else:
            eye, target, lens = (-618-4*(i-37), 0, 137), (-192, 0, 132), 42
        cam = scene.camera
        cam.location = point(eye)
        cam.rotation_euler = (point(target)-cam.location).to_track_quat("-Z", "Y").to_euler()
        cam.data.lens = lens
        scene.render.filepath = str((frames / f"{i:04}.jpg").resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    data, folder = map(Path, sys.argv[1:3])
    if sys.argv[4:] == ["--sequence"]:
        sequence(data, folder, int(sys.argv[3]))
        sys.exit()
    for frame in map(int, sys.argv[4:] or range(4)):
        take(data, folder, folder/f"view{frame}.jpg", frame, int(sys.argv[3]))
