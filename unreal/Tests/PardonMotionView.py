"""№90. Смена режима телефона. Запуск из unreal/ с bpy 4.3 и FFmpeg.
Собрать Tests/PardonMotionView.cpp с -std=c++20 -ISource/Posadka35.
Для старой версии первым указать -IOLD с PosadkaPardon{Scene,Stage,Pose}.h.
PYTHONPATH=../tools/unreal python -B Tests/PardonMotionView.py before after DATA Pardon.jpg
"""
import argparse
from math import radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy

from DeskStrikeView import prop, stream
from FaceStage.ReleaseView import aim, apply, meshes, studio
from preview import Reader, op, point, surface


def render(args):
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = 352, 380
    scene.camera.data.lens = 39.
    # Одна диагностическая камера вместо смены планов 945 → 946.
    aim(scene.camera, point((-119., -36., 137.)), point((-211., -110., 125.)))
    for obj in list(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    lamps = [op('Свет', bpy.data.lights.new('Лампа', 'POINT')) for _ in range(8)]
    commands = [[exe.resolve(), args.data] for exe in (args.before, args.after)]
    material = surface(1, Reader(args.data).rows[1], args.data)
    props = []
    for piece in (6, 7, 8, 11):
        name = f'P35M_{piece}'
        prop(commands[1], piece, name, material)
        props.append(scene.objects[name])
    parts = meshes(args.data)
    size = 4 + 24*sum(n for _, n in parts)
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder, \
            stream(commands[0]) as old, stream(commands[1]) as new:
        for frame in range(2):
            for side, src in enumerate((old, new)):
                row = list(map(float, src.readline().split()))
                if len(row) != 4+6*len(props)+7*len(lamps):
                    raise ValueError('Неверный кадр №90')
                i = 4
                for obj in props:
                    obj.location = point(row[i:i+3])
                    obj.rotation_euler = (0., -radians(row[i+4]), -radians(row[i+3]))
                    obj.hide_render = not row[i+5]
                    i += 6
                for lamp in lamps:
                    lamp.location = point(row[i:i+3])
                    lamp.data.color = row[i+3:i+6]
                    lamp.data.energy, lamp.data.shadow_soft_size = row[i+6]/9., .07
                    i += 7
                apply(parts, src.read(size))
                for mesh, _ in parts:
                    if mesh is not None:
                        obj = scene.objects[mesh.name]
                        obj.location = point(row[:3])
                        obj.rotation_euler = (0., 0., -radians(row[3]))
                scene.render.filepath = str(Path(folder).resolve()/f'{2*frame+side}.png')
                bpy.ops.render.render(write_still=True)
        filters = ['tile=2x2:padding=4:color=0x101c28', 'pad=iw:ih+90:0:48:0x101c28']
        for x, y, height, color, title in (
                (17, 13, 21, '0xffc589', 'До'), ('w/2+19', 13, 21, '0x78e1c5', 'После'),
                (18, 65, 16, 'white', '17,983 с'), (18, 449, 16, 'white', '18,000 с'),
                (16, 'h-29', 16, 'white', '№90    /    Царёв    ·    Звонок и запись    ·    60 Гц'),
                ('w-tw-16', 'h-29', 16, '0xbad1df', 'Blender 4.3 Cycles вне UE')):
            box = ':box=1:boxcolor=0x101c28@0.92:boxborderw=7' if title.endswith(' с') else ''
            filters.append(f"drawtext=font=DejaVu Sans:fontsize={height}:fontcolor={color}:"
                           f"x={x}:y={y}:text='{title}'{box}")
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', Path(folder)/'%d.png',
                        '-vf', ','.join(filters), '-frames:v', '1', '-q:v', '2', args.out], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('before', 'after', 'data', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=24)
    render(parser.parse_args())
