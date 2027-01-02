"""Снятие хвата при прерывании жеста у двери. Запуск из unreal/ с bpy 4.3.
PYTHONPATH=../tools/unreal:Tests python -B Tests/FaceStage/ReleaseView.py \
    BEFORE/stage AFTER/stage DATA UTUG Release.mp4 [--rhythm]
Для обоих стендов нужны P35_RELEASE_MESH и поток WALK из 13 поз.
"""
import argparse
from contextlib import contextmanager
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from DuoPoseView import Source
from PortraitPreview import aim, hero_preview, obj


def meshes(data, outfit=None, *, glasses=False):
    """Постоянные UV и индексы P35H из той же модели, что у стенда."""
    result = []
    with (data/'runtime/hero.rig').open('rb') as rig:
        if struct.unpack('<4sII', rig.read(12)) != (b'P35H', 2, len(hero_preview.LAYERS)):
            raise ValueError('Нужна модель P35H')
        rig.seek(24, 1)
        for name in hero_preview.LAYERS:
            nv, ni, keys = struct.unpack('<III', rig.read(12))
            v = np.fromfile(rig, hero_preview.VERTEX, nv)
            ix = np.fromfile(rig, '<i4', ni)
            rig.seek(keys*28, 1)
            # В WALK очки есть и на улице. Включать только для водителя.
            if name == 'Glasses' and not glasses:
                result.append((None, nv))
                continue
            texture = data
            if name == 'Body' and outfit:
                folder, slot = outfit
                with (folder/'runtime/wardrobe'/f'utug_{slot}.wear').open('rb') as body:
                    magic, version, actor, number, nv, ni, reserved = struct.unpack('<4s6I', body.read(28))
                    if ((magic, version, actor, number, reserved) != (b'P35W', 1, 1, slot, 0)
                            or not 0 < nv <= 65536 or not 0 < ni <= 12*nv or ni % 3):
                        raise ValueError('Неверный заголовок P35W')
                    v = np.fromfile(body, hero_preview.VERTEX, nv)
                    ix = np.fromfile(body, '<i4', ni)
                    if len(ix) != ni or ix.min() < 0 or ix.max() >= nv or body.read(1):
                        raise ValueError('Неверная секция одежды P35W')
                texture = Source(folder/'wardrobe', f'utug_{slot}')
            mesh = bpy.data.meshes.new(name)
            mesh.materials.append(hero_preview.material(texture, name))
            mesh.vertices.add(nv)
            mesh.loops.add(ni)
            mesh.loops.foreach_set('vertex_index', ix)
            mesh.polygons.add(ni//3)
            mesh.polygons.foreach_set('loop_start', np.arange(0, ni, 3, dtype=np.int32))
            mesh.polygons.foreach_set('use_smooth', np.ones(ni//3, dtype=bool))
            mesh.update()
            v['uv'][:, 1] = 1-v['uv'][:, 1]
            mesh.uv_layers.new(name='UV0').data.foreach_set('uv', v['uv'][ix].ravel())
            color = mesh.color_attributes.new('Tint', 'FLOAT_COLOR', 'POINT')
            color.data.foreach_set('color', (v['rgba'].astype('f')/255).ravel())
            obj(name, mesh)
            result.append((mesh, nv))
    return result


def apply(parts, frame):
    if frame[:4] != b'WALK':
        raise ValueError('Ожидался кадр WALK')
    start = 4
    for mesh, count in parts:
        pose = np.frombuffer(frame, '<f4', 6*count, start).reshape(count, 6)
        start += 24*count
        if not np.isfinite(pose).all():
            raise ValueError('Некорректная вершина WALK')
        if mesh is not None:
            mesh.vertices.foreach_set('co', (pose[:, :3]*hero_preview.AXIS*.01).ravel())
            mesh.update()
            mesh.normals_split_custom_set_from_vertices(pose[:, 3:]*hero_preview.AXIS)


def studio(samples, rhythm):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode, scene.render.threads = 'FIXED', 3
    scene.render.resolution_x, scene.render.resolution_y = 440, 440
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.use_persistent_data = True
    scene.cycles.samples = samples
    scene.cycles.seed = 35
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = True
    scene.world = bpy.data.worlds.new('Студия')
    scene.world.color = (.062, .092, .14)
    focus = (.27, -1.23, 1.21) if rhythm else (.23, -1.14, 1.18)
    eye = (-.33, 1.35, 1.50) if rhythm else (-1.48, 1.28, 1.82)
    scene.camera = obj('Камера', bpy.data.cameras.new('Камера'))
    scene.camera.data.lens = 82.
    aim(scene.camera, eye, focus)
    for location, watts, size, color in (
            ((1.25, .65, 2.85), 136, 1.65, (1., .83, .69)),
            ((-1.35, -.20, 2.15), 42, 1.80, (.84, .86, 1.)),
            ((-.62, -2.95, 2.33), 160, 1.15, (.47, .70, 1.))):
        lamp = bpy.data.lights.new('Софтбокс', 'AREA')
        lamp.energy, lamp.size, lamp.color = watts, size, color
        aim(obj('Свет', lamp), location, focus)
    return scene


@contextmanager
def stream(exe, args):
    command = [exe.resolve(), args.data/'runtime/hero.rig', args.utug/'runtime/utug.rig', args.data/'runtime/hero.gait']
    env = dict(os.environ, P35_RELEASE_MESH='rhythm' if args.rhythm else '1')
    with subprocess.Popen(command, env=env, stdout=subprocess.PIPE) as proc:
        yield proc.stdout
        if proc.stdout.read(1):
            raise ValueError(f'Лишние данные WALK от {exe}')
        if proc.wait():
            raise subprocess.CalledProcessError(proc.returncode, command)


def movie(args):
    scene = studio(args.samples, args.rhythm)
    parts = meshes(Source(args.utug, 'utug') if args.rhythm else args.data)
    label = 'Утюг    ·    Отмена жеста' if args.rhythm else 'Царёв    /    Отпускание ручки двери'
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
            stream(args.before, args) as old, stream(args.after, args) as new, \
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
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, command)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('before', 'after', 'data', 'utug', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=6)
    parser.add_argument('--rhythm', action='store_true', help='Утюг прекращает отбивать ритм')
    movie(parser.parse_args())
