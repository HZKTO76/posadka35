"""№79. Билет в плане 727 и проверка зазора с обивкой. Из unreal/:
c++ -std=c++20 -O1 -IOLD -ISource/Posadka35 Tests/HaltTicketView.cpp -o before
c++ -std=c++20 -O1 -ISource/Posadka35 Tests/HaltTicketView.cpp -o after
PYTHONPATH=../tools/unreal python -B Tests/HaltTicketView.py before after DATA Ticket.jpg
Каталог OLD содержит исходные PosadkaHalt{Stage,Body,Set,Props,Run,Cues}.h.
"""
import argparse
from math import radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy

from DeskStrikeView import prop
from FaceStage.ReleaseView import aim, studio
from preview import Reader, op, point, surface


def setup(args, exe):
    command = [exe.resolve()]
    rows = [list(map(float, line.split())) for line in subprocess.check_output(command).splitlines()]
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = 574, 240
    scene.camera.data.clip_start = .001
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.world.color = (.07, .09, .145)
    for obj in list(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    material = surface(1, Reader(args.data).rows[1], args.data)
    for index, x, y, z, yaw, pitch in rows[1:4]:
        name = f'P35M_{int(index)}'
        prop(command, int(index), name, material)
        obj = scene.objects[name]
        obj.location = point((x, y, z))
        obj.rotation_euler = (0., -radians(pitch), -radians(yaw))
    for x, y, z, red, green, blue, flux in rows[4:]:
        lamp = bpy.data.lights.new('Свет', 'POINT')
        lamp.energy, lamp.color, lamp.shadow_soft_size = flux/9., (red, green, blue), .07
        op(lamp.name, lamp).location = point((x, y, z))
    return scene, rows[0], rows[2]


def capture(scene, lens, path):
    aim(scene.camera, point(lens[:3]), point(lens[3:6]))
    scene.camera.data.angle = radians(lens[6])
    scene.render.filepath = str(path.resolve())
    bpy.ops.render.render(write_still=True)


def render(args):
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder:
        # Единый боковой ракурс вдоль кушетки. Первая строка снимается камерой игры.
        side_view = (25., 15., 62.32, 25.2, 32.6, 61.36, 29.)
        labels = []
        for side, exe in enumerate((args.before, args.after)):
            scene, lens, ticket = setup(args, exe)
            capture(scene, lens, Path(folder)/f'{side}.png')
            capture(scene, side_view, Path(folder)/f'{side+2}.png')
            labels.append(f'Z билета   {ticket[3]:.2f} см    /    Наклон   {ticket[5]:.1f}°'.replace('.', ','))
        filters = ['tile=2x2:padding=4:color=0x101c28', 'pad=iw:ih+90:0:48:0x101c28']
        for x, y, height, color, title in (
                (17, 13, 21, '0xffc589', 'До'), ('w/2+19', 13, 21, '0x78e1c5', 'После'),
                ('w/2-tw-19', 15, 16, 'white', labels[0]), ('w-tw-17', 15, 16, 'white', labels[1]),
                (17, 61, 16, 'white', 'План 727'), (17, 308, 16, 'white', 'С торца'),
                (17, 'h-30', 17, 'white', '№79    /    Билет на кушетке    ·    4,0 с после прослушивания'),
                ('w-tw-17', 'h-30', 16, '0xbad1df', 'Blender 4.3 Cycles вне UE')):
            box = ':box=1:boxcolor=0x101c28@0.92:boxborderw=6' if y in (61, 308) else ''
            filters.append(f"drawtext=font=DejaVu Sans:fontsize={height}:fontcolor={color}:"
                           f"x={x}:y={y}:text='{title}'{box}")
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', Path(folder)/'%d.png',
                        '-vf', ','.join(filters), '-frames:v', '1', '-q:v', '2', args.out], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('before', 'after', 'data', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=32)
    render(parser.parse_args())
