"""Сравнение шага в Blender Cycles по двум сборкам Tests/StrideView.cpp.
Из unreal/ с заголовками PosadkaPlant.h и PosadkaLocomotion.h из 9d7d1a6 в OLD.
g++ -std=c++20 -O2 -I OLD -I Source/Posadka35 Tests/StrideView.cpp -o before
g++ -std=c++20 -O2 -I Source/Posadka35 Tests/StrideView.cpp -o after
PYTHONPATH=../tools/unreal:Content/Python:Tests python -B Tests/PivotStrideView.py \
    DATA UTUG ./before ./after Turn.mp4 [--samples 4]
Для первого кадра или двух контрольных стоп-кадров укажите JPEG и --still 0, 1 или 2.
"""
import argparse
from itertools import groupby
from math import radians, cos, sin
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
import numpy as np
from mathutils import Vector
from DuoPoseView import Source
from FeetView import actors, studio


def paths(args):
    def take(exe):
        raw = subprocess.check_output([exe.resolve(), args.data, args.utug])
        return np.frombuffer(raw, '<f4').reshape(31 + 121, 330)
    duo = np.stack([take(args.before), take(args.after)], axis=1)
    if not np.isfinite(duo).all() or not np.array_equal(duo[:, 0, :3], duo[:, 1, :3]):
        raise ValueError('Положение или поворот капсулы расходятся')
    if not np.allclose(duo[[0, 31], :, 3], [[.60], [.85]], atol=.001):
        raise ValueError('Другая начальная фаза шага')
    return duo[:31], duo[31:]


def montage():
    # Сначала одна секунда ходьбы без замедления. Повтор берёт каждый
    # такт симуляции и на полсекунды задерживается на измеренном рывке.
    for hero, (hz, key) in enumerate(((30, 3), (120, 59))):
        for tick in range(0, hz, hz//15):
            yield hero, tick, False, 'Обычная скорость'
        times = range(45, 75) if hero else range(15)
        for tick in times:
            for _ in range(1 if hero else 2):
                yield hero, tick, True, ('Повтор  × 1/8' if hero else 'Повтор  × 1/4')
            if tick == key:
                for _ in range(7):
                    yield hero, tick, True, 'Стоп-кадр'


def captions(clips, sequence):
    filters = ['pad=iw:ih+96:0:36:0x101b26',
               'drawbox=x=iw/2-1:y=36:w=2:h=ih-96:color=0x101b26:t=fill']
    def line(positions, y, size, color, values):
        start = 0
        for words, group in groupby(values):
            end = start + len(list(group))
            for x, word in zip(positions, words, strict=True):
                filters.append(f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:"
                               f"x={x}:y={y}:text='{word}':enable='between(n,{start},{end-1})'")
            start = end

    heroes = ('Царёв    /    −45° сразу    /    30 Гц', 'Утюг    /    −90° плавно    /    120 Гц')
    metrics = ('Скорость колена', 'Δv ботинка')
    info = [[], []]
    timing, cast = [], []
    for hero, tick, zoom, title in sequence:
        cast.append((heroes[hero],))
        timing.append((title, f'Такт {tick:02}'))
        ref = 59 if hero else 3
        for side in (0, 1):
            value = clips[hero][ref, side, 4+hero]
            text = f'{metrics[hero]} на такте {ref}    {value:.2f} м/с'.replace('.', ',')
            info[side].append((('После' if side else 'До'), text))
    for side, color in enumerate(('0xffcb8a', '0x81ecc7')):
        x = 'w/2+16' if side else '16'
        line(['w-tw-16' if side else x], 8, 17, color, [(a,) for a, _ in info[side]])
        line([x], 'h-51', 16, color, [(b,) for _, b in info[side]])
    line(['(w-tw)/2'], 8, 17, 'white', cast)
    line(['16', 'w-tw-16'], 'h-25', 15, 'white', timing)
    line(['(w-tw)/2'], 'h-25', 14, '0xb2c6d8',
         [('P35H  ·  C++  ·  Blender Cycles вне UE',)] * len(sequence))
    return ','.join(filters)


def render(args, hero, clip, keys, folder):
    scene, marks, tips = studio(args.samples)
    scene.render.resolution_x, scene.render.resolution_y = 768, 264
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 273
    scene.render.filepath = str(folder/'pair.png')
    skin = actors(Source(args.utug, 'utug') if hero else args.data)
    bodies = sorted((o for o in scene.objects if o.name.startswith('Царёв')), key=lambda o: o.location.x)
    if len(bodies) != 2:
        raise ValueError('Ожидались два тела P35H')
    # Одна ориентация на весь проход. Камера едет с капсулой, деления
    # пола каждые 25 см остаются на месте относительно мировых координат.
    axis = radians(-215 if hero else -12.5)
    last = None
    for _, tick, zoom, _ in keys:
        if last != (tick, zoom):
            width = 1.25 if zoom else 1.75
            z = .33 if zoom else .48
            scene.camera.data.ortho_scale = 2*width
            scene.camera.location = (0., -4., z + .99)
            scene.camera.rotation_euler = (Vector((0, 0, z))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
            x, y, yaw = clip[tick, 0, :3]
            marks.location.x = tips.location.x = -float((x*cos(axis)+y*sin(axis)) % .25)
            # FeetView читает 27 матриц после одного служебного float.
            skin(clip[tick, :, 5:])
            for body, side in zip(bodies, (-1, 1), strict=True):
                body.location.x = side*width/2
                body.rotation_euler.z = axis-radians(yaw)
            bpy.ops.render.render(write_still=True)
            image = Path(scene.render.filepath).read_bytes()
            last = tick, zoom
        yield image


def main(args):
    clips = paths(args)
    sequence = list(montage())
    if args.still is not None:
        stops = [sequence[0], (0, 3, True, 'Стоп-кадр'), (1, 59, True, 'Стоп-кадр')]
        sequence = [stops[args.still]]
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '15',
               '-vcodec', 'png', '-i', 'pipe:0', '-vf', captions(clips, sequence), '-an', '-threads', '2']
    if args.still is not None:
        command += ['-frames:v', '1', '-q:v', '2']
    else:
        command += ['-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '21',
                    '-maxrate', '405k', '-bufsize', '330k', '-movflags', '+faststart']
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as tmp, \
            subprocess.Popen([*command, args.out], stdin=subprocess.PIPE) as encoder:
        for hero, keys in groupby(sequence, key=lambda row: row[0]):
            for image in render(args, hero, clips[hero], keys, Path(tmp).resolve()):
                encoder.stdin.write(image)
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, command)
    if args.still is None and args.out.stat().st_size > 450000:
        raise ValueError('Превышено 450 КБ')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'before', 'after', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--samples', type=int, default=4)
    parser.add_argument('--still', type=int, choices=(0, 1, 2))
    main(parser.parse_args())
