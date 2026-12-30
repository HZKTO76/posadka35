"""Два актёра из WardPush и WardPose. Blender 4.3 Cycles, постановочный свет вне UE."""
import argparse
import csv
import subprocess
import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import Source, studio
from RiverView import render


def draw(args, name):
    pose = name if name not in ('both', 'grip') else 'rest'
    with (args.poses/(pose+'.csv')).open() as file:
        x, y, z, a, b, c, fov = map(float, next(csv.DictReader(file)).values())
    eye, aim, lens = (x, y, z), (a, b, c), 18/math.tan(math.radians(fov/2))
    if name == 'both':
        eye, aim, lens = (-323, -202, 188), (0, -32, 96), 39
    if name == 'grip':
        eye, aim, lens = (-79, -91, 127), (0, -108, 98), 63
    render(args.data, None, [args.poses/'gurney.p35'], eye=eye, target=aim,
           lens=lens, samples=args.samples, threads=args.threads)
    studio.actor(Source(args.data, 'hero'), args.poses/(pose+'.bin'), 'hero')
    studio.actor(Source(args.utug or args.data, 'utug'), args.poses/(pose+'-utug.bin'), 'utug')
    scene = bpy.context.scene
    scene.view_settings.exposure = -1.43
    if name not in ('both', 'grip'):
        scene.render.resolution_y = round(scene.render.resolution_x/2.39)
    scene.render.resolution_percentage = args.percent
    scene.render.image_settings.quality = 89
    scene.render.filepath = str((args.poses/('pair-'+name+'.jpg')).resolve())
    if args.sequence:
        scene.render.resolution_x = 576
        scene.render.resolution_y = 240
        scene.render.resolution_percentage = 100
        scene.render.filepath = str((args.poses/'frames'/f'{args.frame:04d}.jpg').resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('poses', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--samples', type=int, default=24)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--sequence', action='store_true')
    cli.add_argument('--shot', nargs='+', default=['both', 'knock', 'speech', 'shock', 'rest', 'grip'])
    opt = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if opt.sequence:
        out = opt.poses.resolve()
        (out/'frames').mkdir(exist_ok=True)
        for i in range(7*12):
            opt.frame = i
            subprocess.run([out/'WardPose', opt.data, out, str(i/12)], check=True)
            subprocess.run([out/'WardPush', opt.data, opt.utug or opt.data, out, str(i/12)], check=True)
            draw(opt, 'take')
    else:
        for shot in opt.shot:
            draw(opt, shot)
