"""№21. Каталка P35M и поза Царёва по P35H и P35G. Студийный свет Cycles 4.3 вне UE.
Из unreal/ после WardPose с ../tools/unreal в PYTHONPATH
python -B Tests/WardView.py Content/PosadkaData Saved/Ward
"""
import argparse
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import Source, studio
from RiverView import render


def show(args, name, eye, at, lens):
    render(args.data, None, [args.poses/'gurney.p35'], eye=eye, target=at,
           lens=lens, samples=args.samples, threads=args.threads)
    studio.actor(Source(args.data, 'hero'), args.poses/(name+'.bin'), 'hero')
    scene = bpy.context.scene
    if args.no_denoise:
        scene.cycles.use_denoising = False
    scene.view_settings.exposure = -1.43
    scene.render.resolution_percentage = args.percent
    scene.render.image_settings.quality = 89
    scene.render.filepath = str((args.poses/('Patient'+name.title()+'.jpg')).resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('poses', type=Path)
    cli.add_argument('--samples', type=int, default=20)
    cli.add_argument('--no-denoise', action='store_true', help='For Blender builds without OpenImageDenoise')
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--shot', choices=['knock', 'speech', 'rest', 'shock', 'miss'])
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if options.shot in (None, 'knock'):
        show(options, 'knock', (-244, -35, 323), (0, 0, 94), 47)
    if options.shot in (None, 'speech'):
        show(options, 'speech', (-67, -71, 206), (1, -69, 109), 76)
    if options.shot == 'miss':
        show(options, 'miss', (70, -29, 192), (1, -35, 107), 38)
    if options.shot == 'shock':
        show(options, 'shock', (126, -4, 215), (3, -34, 106), 49)
    if options.shot == 'rest':
        show(options, 'rest', (297, 86, 238), (0, 0, 82), 46)
