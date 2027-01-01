"""Зигзаг Царёва, контрольная камера в системе корпуса. Blender 4.3, вне UE."""
import argparse
from pathlib import Path
import subprocess

import bpy
import numpy as np
from mathutils import Vector

from FeetView import actors, studio


def plot(data, out):
    old, new = (np.fromfile(out / version / 'weave.bin', '<f4').reshape(80, 327)
                for version in ('before', 'after'))
    poses = np.stack((old, new), axis=1)
    if not np.isfinite(poses).all() or not np.array_equal(old[:, :3], new[:, :3]):
        raise ValueError('Пути или повороты капсулы различаются')
    scene, marks, tips = studio(12)
    marks.hide_render = tips.hide_render = True
    scene.render.resolution_x, scene.render.resolution_y = 960, 222
    scene.render.image_settings.file_format = 'PNG'
    # Боковая камера следует за капсулой и её азимутом, но не за тазом.
    scene.camera.location = (0, -4, .55)
    scene.camera.rotation_euler = (Vector((0, 0, .295))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    skin = actors(data)
    bodies = sorted((o for o in scene.objects if o.name.startswith('Царёв')), key=lambda o: o.location.x)
    assert len(bodies) == 2
    command = ['convert']
    for tick in (48, 72):
        # Перед первым поворотом в файле 48 тактов разбега, хранится каждый третий.
        skin(poses[(tick+48)//3, :, 2:])
        low = [min(v.co.z for v in obj.data.vertices)*1000 for obj in bodies]
        print(tick, *low, flush=True)
        path = out / f'feet{tick}.png'
        scene.render.filepath = str(path.resolve())
        bpy.ops.render.render(write_still=True)
        command.extend(['(', path.name, '-background', '#101922', '-gravity', 'north', '-splice', '0x44',
                        '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-pointsize', '20'])
        for x, title, color, height in zip((18, 498), ('До', 'После'), ('#ffd293', '#80e4bc'), low, strict=True):
            caption = f'{title}    /    {tick/120:.2f} с     ·     просвет {max(0.,height):.1f} мм'.replace('.', ',')
            command.extend(['-fill', color, '-annotate', f'+{x}+10', caption])
        command.extend(['-fill', '#101922', '-draw', 'rectangle 479,44 480,265', ')'])
    command.extend(['-append', '+repage', '-background', '#101922', '-gravity', 'south', '-splice', '0x44',
                    '-gravity', 'southwest', '-font', 'DejaVu-Sans', '-pointsize', '19',
                    '-fill', '#c9d5dd', '-annotate', '+18+11', 'Царёв    /    Бег зигзагом    ·    120 Гц',
                    '-gravity', 'southeast', '-annotate', '+18+11', 'Blender 4.3 Cycles    ·    вне UE',
                    '-quality', '86', 'Weave.jpg'])
    subprocess.run(command, check=True, cwd=out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    plot(args.data, args.out)
