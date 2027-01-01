"""Два экспорта PivotClip по 120 Гц. Сравнение в Blender 4.3, вдвое медленнее игры."""
import argparse
from math import radians
from pathlib import Path
import subprocess

import bpy
import numpy as np

from FeetView import actors, studio


def compare(args):
    before, after = (np.fromfile(file, '<f4').reshape(80, 326) for file in (args.before, args.after))
    pair = np.stack((before, after), axis=1)
    if not np.isfinite(pair).all() or not np.array_equal(before[:, :2], after[:, :2]):
        raise ValueError("Положение и поворот корпуса в сравниваемых записях должны совпадать")
    out = args.out.resolve()
    out.mkdir(exist_ok=True, parents=True)
    scene, marks, tips = studio(args.samples)
    skin = actors(args.data)
    bodies = [obj for obj in scene.objects if obj.name.startswith('Царёв')]
    if len(bodies) != 2:
        raise ValueError('Нужны две модели из FeetView')
    for i, frame in enumerate(pair):
        pos, yaw = frame[0, :2]
        # FeetView пропускает первое поле и читает следующие 27 матриц.
        skin(frame[:, 1:])
        for body in bodies:
            body.rotation_euler.z = -radians(yaw)
        marks.location.x = tips.location.x = -float(pos % .25)
        scene.render.filepath = str(out / f'turn{i:02}.jpg')
        bpy.ops.render.render(write_still=True)
    motion = 'Смена шага W/S' if args.switch else 'Разворот 180°'
    labels = [(12, 'До', '0xffcd83'), (332, 'После', '0x79e4b7'),
              (92, motion + '  ·  ×0,5', 'white'), (454, 'Blender 4.3  ·  вне UE', 'white')]
    filters = 'pad=640:240:0:28:color=0x101b25,drawbox=x=319:y=0:w=2:h=240:c=0x101b25:t=fill'
    for x, label, color in labels:
        filters += f",drawtext=font=DejaVu Sans:fontsize=15:fontcolor={color}:x={x}:y=6:text='{label}'"
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-framerate', '20', '-i', 'turn%02d.jpg',
                    '-frames:v', '80', '-vf', filters, '-c:v', 'libx264', '-pix_fmt', 'yuv420p',
                    '-an', '-crf', '22', '-movflags', '+faststart', '-threads', '3', 'Pivot.mp4'],
                   check=True, cwd=out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('data', 'before', 'after', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=4)
    parser.add_argument('--switch', action='store_true', help='Два экспорта RunTurns')
    compare(parser.parse_args())
