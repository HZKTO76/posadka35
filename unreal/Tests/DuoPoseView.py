"""Blender 4.3 Cycles after Tests/DuoPose.cpp. From unreal/
python Tests/DuoPoseView.py Content/PosadkaData Saved/Duo [--utug OtherData]
The matching C++ test emits both actors in world space using the P35H rigs.
"""
import argparse
from pathlib import Path
import subprocess
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CarryView as studio


class Source:
    """Feed the shared mesh reader each actor's own UVs and material files."""
    def __init__(self, data, name):
        self.data = data
        self.name = name

    def __truediv__(self, key):
        if key == 'runtime/hero.rig':
            return self.data/'runtime'/(self.name+'.rig')
        if key == 'hero':
            return self.data/self.name
        raise KeyError(key)


def draw(args, name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = 1024
    scene.render.resolution_y = 512
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 4
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 257
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = True
    studio.studio()
    studio.aim(scene.camera, (4.2, 0, 1.545), (.06, 0, 1.40))
    scene.camera.data.lens = 82
    for actor in ('hero', 'utug'):
        src = args.utug if actor == 'utug' and args.utug else args.data
        studio.actor(Source(src, actor), args.out/(name+'-'+actor+'.bin'), actor)
    scene.render.filepath = str((args.out/(name+'.png')).resolve())
    bpy.ops.render.render(write_still=True)


def comparison(out, keys):
    # Native pixels. Put the annotation outside both camera views.
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    for key in keys:
        command.extend(['-i', key+'.png'])
    filters = [
        '[0:v][1:v]hstack=inputs=2[a]',
        '[2:v][3:v]hstack=inputs=2[b]',
        '[a][b]vstack=inputs=2,pad=2048:1134:0:55:color=0x0d171f',
    ]
    titles = [(24, 11, 'До'), (1048, 11, 'После'),
              (1300, 11, 'Царёв и Утюг   /   Blender 4.3 Cycles   /   Вне UE'),
              (24, 1092, 'Верхний ряд   ·   Утюг ждёт, 2 с'),
              (1048, 1092, 'Нижний ряд   ·   Царёв ждёт, 5 с')]
    suffix = ''.join(f",drawtext=font=DejaVu Sans:fontsize=30:fontcolor=white:x={x}:y={y}:text='{t}'"
                     for x, y, t in titles)
    subprocess.run(command+['-filter_complex', ';'.join(filters)+suffix, '-frames:v', '1',
                            '-q:v', '2', '-threads', '1', 'DuoPose.jpg'], cwd=out, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--samples', type=int, default=18)
    cli.add_argument('--board-only', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    shots = [f'{version}-{role}' for role in ('utug', 'tsarev') for version in ('before', 'after')]
    if not options.board_only:
        for shot in shots:
            draw(options, shot)
    comparison(options.out, shots)
