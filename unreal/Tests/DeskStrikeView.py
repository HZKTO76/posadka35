"""№91. Стук по трубе. Запуск из unreal/ с bpy 4.3 и FFmpeg.
PYTHONPATH=../tools/unreal python -B Tests/DeskStrikeView.py BEFORE AFTER DATA UTUG DeskStrike.mp4
Обе сборки Tests/DeskStrike.cpp экспортируют позы WALK, трубу и стол.
"""
import argparse
from contextlib import contextmanager
from math import radians
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import bpy
import numpy as np

from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import AXIS, VERTEX, Reader, op, point, surface


def prop(command, piece, name, material):
    """Одна секция MI_1 в памяти. Цвет и отделка читаются как в preview.Reader."""
    raw = subprocess.check_output([*command, '--piece', str(piece)])
    tag, version, groups, mid, nv, ni = struct.unpack_from('<4s5I', raw)
    if (tag, version, groups, mid) != (b'P35M', 1, 1, 1) or len(raw) != 24 + nv*VERTEX.itemsize + ni*4:
        raise ValueError(f'Некорректная секция P35M {piece}')
    v = np.frombuffer(raw, VERTEX, nv, 24)
    ix = np.frombuffer(raw, '<i4', ni, 24 + nv*VERTEX.itemsize)
    if ni % 3 or ix.min() < 0 or ix.max() >= nv:
        raise ValueError(f'Некорректная сетка P35M {piece}')
    mesh = bpy.data.meshes.new(name)
    mesh.materials.append(material)
    mesh.from_pydata((v['p']*AXIS*.01).tolist(), [], ix.reshape(-1, 3).tolist())
    mesh.polygons.foreach_set('use_smooth', np.ones(ni//3, dtype=bool))
    tint = mesh.color_attributes.new('Tint', 'FLOAT_COLOR', 'POINT')
    tint.data.foreach_set('color', (v['rgba'].astype('f') / 255).ravel())
    finish = np.zeros((nv, 3), dtype='f')
    finish[:, :2] = np.clip(-12.-v['uv'], (.045, 0.), 1.)
    attr = mesh.attributes.new('P35Finish', 'FLOAT_VECTOR', 'POINT')
    attr.data.foreach_set('vector', finish.ravel())
    mesh.normals_split_custom_set_from_vertices(v['n']*AXIS)
    op(name, mesh)


def camera(scene, command):
    # Реальный план 978, сантиметры UE → метры Blender, отражаем ось Y.
    values = tuple(map(float, subprocess.check_output([*command, '--camera']).split()))
    scene.camera.data.angle = radians(values[6])
    aim(scene.camera, point(values[:3]), point(values[3:6]))


def setup(args, command):
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = 478, 200
    scene.camera.data.clip_start = .01
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    camera(scene, command)
    for lamp in list(scene.objects):
        if lamp.type == 'LIGHT':
            bpy.data.objects.remove(lamp, do_unlink=True)
    # Постоянные источники кабинета из PosadkaDeskStage.h, как в StarletView.
    for xyz, color, flux in (
            ((84, 36, 112), (1., .65, .32), 128),
            ((34, -22, 183), (1., .79, .59), 204),
            ((-49, 42, 159), (.24, .67, 1.), 348),
            ((158, -41, 189), (.43, .61, 1.), 508),
            ((77, -118, 126), (.63, .76, 1.), 61),
            ((-127, -79, 160), (1., .63, .24), 589*.16)):
        lamp = bpy.data.lights.new('Свет', 'POINT')
        lamp.energy, lamp.color, lamp.shadow_soft_size = flux/9., color, .07
        op(lamp.name, lamp).location = point(xyz)
    material = surface(1, Reader(args.data).rows[1], args.data)
    prop(command, 3, 'Труба', material)
    prop(command, 5, 'Стол', material)
    return scene


@contextmanager
def stream(command):
    with subprocess.Popen([*command, '--mesh'], stdout=subprocess.PIPE) as proc:
        yield proc.stdout
        if proc.stdout.read(1):
            raise ValueError('Лишние данные WALK')
        if proc.wait():
            raise subprocess.CalledProcessError(proc.returncode, command)



def movie(args):
    old_cmd = [args.before.resolve(), args.data, args.utug]
    new_cmd = [args.after.resolve(), args.data, args.utug]
    scene = setup(args, new_cmd)
    parts = meshes(Source(args.utug, 'utug'))
    label = '№91    /    Утюг отвечает стуком по трубе'
    size = 4 + 24*sum(n for _, n in parts)
    # Каждый кадр отрисован поочерёдно на одной и той же камере.
    # 30 исходных пар в секунду показываем при 7,5 пары в секунду.
    filters = ['tile=2x1', 'pad=iw:ih+78:0:38:0x101c28',
               'drawbox=x=iw/2-1:y=0:w=2:h=ih-40:c=0x101c28:t=fill']
    for x, y, color, title in (
            (16, 9, '0xffc589', 'До'), ('w/2+16', 9, '0x78e1c5', 'После'),
            (16, 'h-29', 'white', label+'    ·    ×0,25'),
            ('w-tw-16', 'h-29', '0xbad1df', 'Blender 4.3 Cycles вне UE')):
        filters.append(f"drawtext=font=DejaVu Sans:fontsize=17:fontcolor={color}:x={x}:y={y}:text='{title}'")
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '15',
               '-vcodec', 'png', '-i', 'pipe:0', '-vf', ','.join(filters), '-an', '-r', '15/2',
               '-c:v', 'libx264', '-crf', '19', '-pix_fmt', 'yuv420p', '-threads', '2',
               '-movflags', '+faststart', args.out]
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder, \
            stream(old_cmd) as old, stream(new_cmd) as new, \
            subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
        path = Path(folder).resolve()/'frame.png'
        scene.render.filepath = str(path)
        for i in range(13):
            first, second = old.read(size), new.read(size)
            if len(first) != size or len(second) != size:
                raise ValueError(f'Поток WALK оборвался на кадре {i}')
            for j, frame in enumerate((first, second)):
                if not j or frame != first:
                    apply(parts, frame)
                    bpy.ops.render.render(write_still=True)
                    png = path.read_bytes()
                    path.unlink()
                encoder.stdin.write(png)
            if args.stills and i == 3:
                # Одна и та же новая поза в двух ракурсах. Первый контакт через 100 мс.
                for original, suffix in ((False, 'new'), (True, 'old')):
                    camera(scene, old_cmd if original else new_cmd)
                    image = args.out.with_name(f'{args.out.stem}-camera-{suffix}.jpg')
                    scene.render.filepath = str(image.resolve())
                    scene.render.image_settings.file_format = 'JPEG'
                    scene.render.image_settings.quality = 95
                    bpy.ops.render.render(write_still=True)
                camera(scene, new_cmd)
                scene.render.filepath = str(path)
                scene.render.image_settings.file_format = 'PNG'
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, command)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('before', 'after', 'data', 'utug', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=6)
    parser.add_argument('--stills', action='store_true', help='Снять кадр 3 в обоих ракурсах')
    movie(parser.parse_args())
