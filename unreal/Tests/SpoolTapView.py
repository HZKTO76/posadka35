"""№78. План 706 с нажатием в 1,8 с. Из unreal/ с bpy 4.3 и FFmpeg:
c++ -std=c++20 -O1 -IOLD -ISource/Posadka35 Tests/SpoolTapView.cpp -o before
c++ -std=c++20 -O1 -ISource/Posadka35 Tests/SpoolTapView.cpp -o after
PYTHONPATH=../tools/unreal python -B Tests/SpoolTapView.py before after DATA UTUG SpoolTap.mp4
"""
import argparse
from math import radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy

from DeskStrikeView import prop, stream
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import Reader, op, point, surface


def setup(args, commands):
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = 478, 200
    scene.camera.data.clip_start = .01
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.world.color = (.07, .09, .145)
    for obj in list(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    lamps = [op('Свет', bpy.data.lights.new('Лампа', 'POINT')) for _ in range(9)]
    material = surface(1, Reader(args.data).rows[1], args.data)
    # Геометрия для каждой версии берётся из её собственной сборки.
    props = [[], []]
    for side, command in enumerate(commands):
        for piece in (1, 2, 6, 7, 8, 9):
            name = f'P35M_{side}_{piece}'
            prop(command, piece, name, material)
            props[side].append(scene.objects[name])
    parts = meshes(Source(args.utug, 'utug'))
    return scene, props, lamps, parts


def camera(scene, values):
    aim(scene.camera, point(values[:3]), point(values[3:6]))
    scene.camera.data.angle = radians(values[6])


def pose(src, values, side, scene, props, lamps, parts):
    if len(values) != 11+6*len(props[side])+7*len(lamps)+2:
        raise ValueError('Неверный кадр 706')
    for obj in props[1-side]:
        obj.hide_render = True
    i = 11
    for obj in props[side]:
        obj.location = point(values[i:i+3])
        obj.rotation_euler = (0., -radians(values[i+4]), -radians(values[i+3]))
        obj.hide_render = not values[i+5]
        i += 6
    for lamp in lamps:
        lamp.location = point(values[i:i+3])
        lamp.data.color = values[i+3:i+6]
        lamp.data.energy, lamp.data.shadow_soft_size = values[i+6]/9., .07
        i += 7
    size = 4 + 24*sum(n for _, n in parts)
    frame = src.read(size)
    if len(frame) != size:
        raise ValueError('Неполный кадр WALK')
    apply(parts, frame)
    for mesh, _ in parts:
        if mesh is not None:
            obj = scene.objects[mesh.name]
            obj.location = point(values[7:10])
            obj.rotation_euler = (0., 0., -radians(values[10]))


def movie(args):
    commands = [[exe.resolve(), args.data, args.utug] for exe in (args.before, args.after)]
    scene, props, lamps, parts = setup(args, commands)
    # Каждый кадр 706 в 2,39:1. Одна пара на 1/30 с исходного движения.
    filters = ['tile=2x1', 'pad=iw:ih+78:0:38:0x101c28',
               'drawbox=x=iw/2-1:y=0:w=2:h=ih-40:c=0x101c28:t=fill']
    for x, y, color, title in (
            (16, 9, '0xffc589', 'До'), ('w/2+16', 9, '0x78e1c5', 'После'),
            (16, 'h-29', 'white', '№78    /    Утюг ставит метку    ·    ×0,25'),
            ('w-tw-16', 'h-29', '0xbad1df', 'Blender 4.3 Cycles вне UE')):
        filters.append(f"drawtext=font=DejaVu Sans:fontsize=17:fontcolor={color}:x={x}:y={y}:text='{title}'")
    args.out.parent.mkdir(exist_ok=True, parents=True)
    frames = []
    with TemporaryDirectory(dir=args.out.parent) as folder, \
            stream(commands[0]) as old, stream(commands[1]) as new:
        path = Path(folder).resolve()/'frame.png'
        scene.render.filepath = str(path)
        for i in range(17):
            rows = [list(map(float, src.readline().split())) for src in (old, new)]
            # Для сравнения жеста оба дубля снимаем новой камерой.
            camera(scene, rows[1])
            for side, src in enumerate((old, new)):
                pose(src, rows[side], side, scene, props, lamps, parts)
                bpy.ops.render.render(write_still=True)
                frames.append(path.read_bytes())
                path.unlink()
                gap, travel = rows[side][-2:]
                text = f'Зазор {gap:.1f} мм    /    Ход {travel:.1f} мм'.replace('.', ',')
                filters.append("drawtext=font=DejaVu Sans:fontsize=16:fontcolor=white:"
                               f"x=w*{side+1}/2-tw-16:y=10:text='{text}':enable='eq(n,{i})'")
            filters.append("drawtext=font=DejaVu Sans:fontsize=16:fontcolor=white:"
                           f"x=(w-tw)/2:y=h-29:text='+{1000*i/30:.0f} мс':enable='eq(n,{i})'")
            if i == 3 and args.stills:
                # Для сравнения камер оставляем только новую позу, +100 мс.
                for suffix, row in zip(('old', 'new'), rows):
                    camera(scene, row)
                    image = args.out.with_name(f'{args.out.stem}-camera-{suffix}.jpg')
                    scene.render.filepath = str(image.resolve())
                    scene.render.image_settings.file_format = 'JPEG'
                    scene.render.image_settings.quality = 95
                    bpy.ops.render.render(write_still=True)
                scene.render.filepath = str(path)
                scene.render.image_settings.file_format = 'PNG'
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '15',
               '-vcodec', 'png', '-i', 'pipe:0', '-vf', ','.join(filters), '-an', '-r', '15/2',
               '-c:v', 'libx264', '-crf', '21', '-pix_fmt', 'yuv420p', '-threads', '2',
               '-movflags', '+faststart', args.out]
    subprocess.run(command, input=b''.join(frames), check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('before', 'after', 'data', 'utug', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=8)
    parser.add_argument('--stills', action='store_true', help='Кадр +100 мс в обоих ракурсах')
    movie(parser.parse_args())
