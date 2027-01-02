"""Blender 4.3. Run from unreal/ with UtugSeamView EXE, DATA, UTUG, OUT.

The three WALK poses and UVs come from the same P35H as Tests/UtugHem.py.
Cameras are fixed in metres for comparing two bakes without auto-framing.
"""
import argparse
from pathlib import Path
import subprocess

import bpy
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio

# One group per pose, in the order emitted by UtugSeamView.cpp. The seat
# detail looks straight into the fold, retaining the full jacket and legs.
VIEWS = {
    'walk': (
        ('buttons', (.56, -.055, 1.028), (.164, .006, 1.010), 78),
        ('front', (.627, .177, .82), (.162, .018, .852), 61),
        ('back', (-.752, .143, .841), (-.111, .018, .890), 59),
    ),
    'run': (
        ('buttons', (.56, -.088, .829), (.163, .006, .980), 72),
        ('front', (.595, .154, .804), (.167, .017, .849), 60),
        ('back', (-.733, -.112, .812), (-.105, .005, .890), 59),
    ),
    'drive': (
        ('buttons', (.126, -.013, .505), (.111, -.013, .431), 26),
        ('front', (.532, -.071, .644), (.131, .0, .461), 65),
        ('back', (-.653, .098, -.10), (-.046, .0, .204), 67),
    ),
}


def render(args):
    scene = studio(args.samples, False)
    parts = meshes(Source(args.utug, 'utug'))
    size = 4+24*sum(n for _, n in parts)
    scene.camera.data.clip_start = .003
    scene.render.resolution_x, scene.render.resolution_y = 480, 300
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 97
    scene.view_settings.exposure = 1.7
    args.out.mkdir(exist_ok=True, parents=True)
    for ob in scene.objects:
        if ob.type == 'LIGHT':
            aim(ob, ob.location, (.08, 0., .72))
    # Fixed fill low enough to see the shaded underside of the folded lap.
    fill = bpy.data.lights.new("Fill", "AREA")
    fill.energy, fill.size = 10., .75
    lamp = bpy.data.objects.new("Fill", fill)
    scene.collection.objects.link(lamp)
    aim(lamp, (.84, -.12, .20), (.12, 0., .615))
    command = [args.exe.resolve(), args.data, args.utug]
    with subprocess.Popen(command, stdout=subprocess.PIPE) as proc:
        for pose, views in VIEWS.items():
            frame = proc.stdout.read(size)
            if len(frame) != size:
                raise ValueError(f'Short WALK pose: {pose}')
            apply(parts, frame)
            for detail, eye, target, lens in views:
                scene.camera.data.lens = lens
                aim(scene.camera, eye, target)
                scene.render.filepath = str(args.out.resolve()/f'{pose}-{detail}.jpg')
                bpy.ops.render.render(write_still=True)
        if proc.stdout.read(1) or proc.wait():
            raise RuntimeError('Invalid WALK stream')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--samples', type=int, default=16)
    render(cli.parse_args())
