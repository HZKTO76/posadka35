"""№40. Кроп плана 164 в Blender 4.3 Cycles при одинаковом студийном свете.
Из unreal/ с bpy 4.3, FFmpeg и DejaVu Sans:
c++ -std=c++20 -O1 -ISource/Posadka35 Tests/ShotEyesView.cpp -o eyes
PYTHONPATH=../tools/unreal python -B Tests/ShotEyesView.py ./eyes DATA UTUG Eyes.jpg
"""
import argparse
from math import radians
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

from FaceStage.ReleaseView import Source, aim, apply, meshes, studio


def point(xyz):
    return Vector((xyz[0]*.01, -xyz[1]*.01, xyz[2]*.01))


def render(args):
    raw = subprocess.check_output([args.export.resolve(), args.data, args.utug])
    shot = struct.unpack_from('<10f', raw)
    scene = studio(args.samples, True)
    width, height = 1912, 800
    frame = scene.render
    frame.resolution_x, frame.resolution_y = width, height
    camera = scene.camera
    camera.data.sensor_fit = 'HORIZONTAL'
    camera.data.angle = radians(shot[6])
    aim(camera, point(shot[:3]), point(shot[3:6]))
    focus = point(shot[7:])
    for obj in scene.objects:
        if obj.type == 'LIGHT':
            aim(obj, obj.location, focus)
    bpy.context.view_layer.update()
    px, py, depth = world_to_camera_view(scene, camera, focus)
    x, y = round(px*width), round(py*height)-20
    if depth <= 0 or not (230 <= x <= width-230 and 150 <= y <= height-150):
        raise ValueError('Глаза вышли за границы плана 164')
    frame.use_border = frame.use_crop_to_border = True
    frame.border_min_x, frame.border_max_x = (x-230)/width, (x+230)/width
    frame.border_min_y, frame.border_max_y = (y-150)/height, (y+150)/height
    parts = meshes(Source(args.utug, 'utug'))
    size = 4 + 24*sum(n for _, n in parts)
    if len(raw) != 40+2*size:
        raise ValueError('Ожидались параметры плана 164 и две сетки WALK')
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder:
        for i in range(2):
            apply(parts, raw[40+i*size:40+(i+1)*size])
            frame.filepath = str(Path(folder).resolve()/f'{i}.png')
            bpy.ops.render.render(write_still=True)
        filters = ['tile=2x1:padding=4:color=0x101c28', 'pad=iw:ih+86:0:44:0x101c28']
        for x, y, size_px, color, title in (
                (17, 12, 20, '0xffc589', 'До'), ('w/2+19', 12, 20, '0x78e1c5', 'После'),
                (17, 'h-30', 17, 'white', '№40    /    Утюг    ·    План 164    ·    1,80 с'),
                ('w-tw-17', 'h-30', 16, '0xbad1df', 'Фрагмент кадра    /    Blender 4.3 Cycles вне UE')):
            filters.append(f"drawtext=font=DejaVu Sans:fontsize={size_px}:fontcolor={color}:"
                           f"x={x}:y={y}:text='{title}'")
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', Path(folder)/'%d.png',
                        '-vf', ','.join(filters), '-frames:v', '1', '-q:v', '3', args.out], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('export', 'data', 'utug', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=24)
    render(parser.parse_args())
