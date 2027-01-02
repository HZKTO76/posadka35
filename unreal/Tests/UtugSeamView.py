"""UtugSeamView EXE DATA UTUG OUT. Same cameras and lighting before/after."""
import argparse
from pathlib import Path
import subprocess

import bpy
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio

VIEWS = [
    ('walk', (1.20, .37, .80), (.04, 0., .80), 65),
    ('run', (-.72, 1.12, .56), (-.06, 0., .56), 51),
    ('drive', (.95, -.92, .72), (.24, 0., .33), 51),
]


def render(args):
    scene = studio(args.samples, False)
    parts = meshes(Source(args.utug, 'utug'))
    size = 4+24*sum(n for _, n in parts)
    scene.render.resolution_x, scene.render.resolution_y = 480, 300
    scene.view_settings.exposure = 1.15
    args.out.mkdir(exist_ok=True, parents=True)
    for ob in scene.objects:
        if ob.type == 'LIGHT':
            aim(ob, ob.location, (.08, 0., .72))
    with subprocess.Popen([args.exe.resolve(), args.data, args.utug], stdout=subprocess.PIPE) as proc:
        for name, eye, target, lens in VIEWS:
            apply(parts, proc.stdout.read(size))
            scene.camera.data.lens = lens
            aim(scene.camera, eye, target)
            scene.render.filepath = str(args.out.resolve()/(name+'.png'))
            bpy.ops.render.render(write_still=True)
        if proc.stdout.read(1) or proc.wait():
            raise RuntimeError('Invalid WALK stream')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--samples', type=int, default=12)
    render(cli.parse_args())
