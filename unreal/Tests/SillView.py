"""Full-height check of the 2114 driver's sill, Blender 4.3 Cycles.

From unreal/ with PYTHONPATH=../tools/unreal:Content/Python:Tests:
python -B Tests/SillView.py EXE DATA UTUG OUT --panels PATH --actor tsarev --frames 0,1,2
Use --view high for a second look down between the door and the sill.
Each actor uses his own P35H geometry, UVs and textures. No pose is interpolated.
"""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
from DoorMotionView import PANEL, vehicle
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import point, Reader


# Blender metres relative to the standing actor. Look from behind the moving
# edge of the door so that the open leaf does not hide the feet on approach.
VIEWS = {
    'side': ((-1.58, 2.38, 1.22), (-.04, -.42, .87), 44.),
    'high': ((-.98, 1.77, 3.12), (0., -.46, .65), 42.),
}


def render(args):
    scene = studio(args.samples, False)
    parts = meshes(Source(args.utug, 'utug') if args.actor == 'utug' else args.data)
    size = 4 + 24*sum(count for _, count in parts)
    scene.render.resolution_x = scene.render.resolution_y = 576
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 94
    scene.view_settings.exposure = .34
    eye, focus, scene.camera.data.lens = VIEWS[args.view]
    aim(scene.camera, eye, focus)
    for light in scene.objects:
        if light.type == 'LIGHT':
            aim(light, light.location, (.02, -.42, .78))

    door, center = vehicle(args.data, args.panels)
    Reader(args.data).place("saray_steering",center+point((-6.,0.,-2.)))
    args.out.mkdir(exist_ok=True, parents=True)
    cmd = [args.exe.resolve(), args.data, args.utug, args.actor, args.frames]
    if args.before:
        cmd.extend(['20', 'before'])
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as proc:
        for key in args.frames.split(','):
            transform = proc.stdout.read(PANEL.size)
            frame = proc.stdout.read(size)
            if len(transform) != PANEL.size or len(frame) != size:
                raise ValueError(f'Incomplete panel or WALK pose for {args.actor} at {key}')
            x, y, yaw = PANEL.unpack(transform)
            if not all(map(math.isfinite, (x, y, yaw))):
                raise ValueError(f'Invalid door transform at {key}')
            door.location = center + point((x, y, 0.))
            door.rotation_euler.z = -math.radians(yaw)
            apply(parts, frame)
            name = f'{args.actor}_{args.view}_{int(key):02d}.jpg'
            scene.render.filepath = str(args.out.resolve()/name)
            bpy.ops.render.render(write_still=True)
        if proc.stdout.read(1) or proc.wait():
            raise RuntimeError('Invalid panel/WALK stream')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True)
    cli.add_argument('--actor', choices=('utug', 'tsarev'), required=True)
    cli.add_argument('--before', action='store_true', help='short 15-degree pull, frames 0..8')
    cli.add_argument('--frames', required=True, help='comma-separated frame indices')
    cli.add_argument('--view', choices=VIEWS, default='side')
    cli.add_argument('--samples', type=int, default=5)
    options = cli.parse_args()
    indices = options.frames.split(',')
    if not all(i.isascii() and i.isdecimal() for i in indices) or len(set(map(int, indices))) != len(indices):
        cli.error('--frames requires distinct nonnegative integers, e.g. 0,1,2')
    render(options)
