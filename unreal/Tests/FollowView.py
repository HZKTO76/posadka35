"""Blender 4.3 Cycles, P35H, flat floor. After Tests/FollowPose.cpp, from unreal/
python Tests/FollowView.py Content/PosadkaData Saved/Follow [--utug UtugData] [--shoes]
Requires bpy or blender -b -P ... -- and ffmpeg with drawtext, DejaVu Sans.
"""
import argparse
import csv
import math
from pathlib import Path
import subprocess
import sys

import bpy
from mathutils import Vector
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import Source, studio

WIDTH, HEIGHT = 1104, 612
NAMES = ('hero', 'utug')
SHOTS = ('tsarev', 'utug')
VERSIONS = ('before', 'after')
AZIMUTH = math.radians(52)
CAMERA = (9., 0., 1.52)
AIM = (0., 0., .91)


def load_table(folder):
    with (folder/'FollowPose.csv').open(encoding='utf-8', newline='') as data:
        rows = list(csv.DictReader(data))
    result = {}
    for row in rows:
        actor = int(row['actor'])
        result.setdefault(row['tag'], {})[actor] = {k: float(v) for k, v in row.items() if k != 'tag'}
    return result


def frame(folder, shot):
    """Fit both takes to ONE camera. All transforms below are rigid in metres."""
    points = []
    for version in VERSIONS:
        for actor in NAMES:
            path = folder/f'{shot}-{version}-{actor}.bin'
            poses = np.fromfile(path, '<f4', offset=4).reshape(-1, 6)
            points.append(poses[:, :3])
    ue = np.vstack(points)*.01
    c, s = math.cos(AZIMUTH), math.sin(AZIMUTH)
    local = ue @ np.array([[c, s, 0], [s, -c, 0], [0, 0, 1]])
    offset = -(local.min(axis=0)+local.max(axis=0))*.5
    offset[2] = 0
    local += offset
    # Perspective compensation for the closer, larger silhouette.
    depth = np.asarray(CAMERA)-np.asarray(AIM)
    depth /= np.linalg.norm(depth)
    up = np.cross(depth, (0, 1, 0))
    dist = (np.asarray(CAMERA)-local) @ depth
    for _ in range(3):
        proj = local[:, 1]/dist
        dy = -(proj.min()+proj.max())*.5*CAMERA[0]
        offset[1] += dy
        local[:, 1] += dy
    x = np.abs(local[:, 1]/dist)
    y = np.abs(((local-np.asarray(CAMERA)) @ up)/dist)
    lens = min(15.9/x.max(), 15.4*HEIGHT/(WIDTH*y.max()))
    return Vector(offset), float(lens), float(local[:, 0].min())


def studio_floor(back):
    # Subtle stationary metre guides make the travel readable between panels.
    sweep = bpy.data.objects['Backdrop']
    sweep.location.x = min(0., back)
    sweep.scale.y = 2
    mat = bpy.data.materials.new('Floor guides')
    mat.diffuse_color = (.117, .154, .191, 1)
    mat.roughness = .93
    vertices, faces = [], []
    def strip(x, y, w, h):
        n = len(vertices)
        vertices.extend([(x, y, .0002), (x+w, y, .0002), (x+w, y+h, .0002), (x, y+h, .0002)])
        faces.append((n, n+1, n+2, n+3))
    first = math.floor(back)
    for i in range(-6, 7):
        strip(first, i-.004, 7-first, .008)
    for j in range(first, 7):
        for i in range(-6, 6):
            strip(j, i+.004, .008, .992)
    mesh = bpy.data.meshes.new('Metre grid')
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(mat)
    studio.obj('Metre grid', mesh)


def draw(args, tag, layout):
    offset, lens, back = layout
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 4
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 421
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = True
    studio.studio()
    studio_floor(back)
    for lamp in [o for o in scene.objects if o.type == 'LIGHT']:
        lamp.location *= 1.55
        lamp.data.energy *= 2.30
        lamp.data.size *= 1.42
        studio.aim(lamp, lamp.location, (0, 0, 1.0))
    if args.shoes:
        studio.aim(scene.camera, (3.12, 0, .20), (0, 0, .173))
    else:
        studio.aim(scene.camera, CAMERA, AIM)
    scene.camera.data.lens = lens
    for name in NAMES:
        data = args.utug if name == 'utug' and args.utug else args.data
        studio.actor(Source(data, name), args.out/f'{tag}-{name}.bin', name)
        for obj in scene.objects:
            if obj.name.startswith(name+'_'):
                obj.location = offset
                obj.rotation_euler.z = math.pi/2 if args.shoes else AZIMUTH
    prefix = 'shoes-' if args.shoes else ''
    scene.render.filepath = str((args.out/(prefix+tag+'.png')).resolve())
    bpy.ops.render.render(write_still=True)


def board(out, table):
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    for shot in SHOTS:
        for v in VERSIONS:
            command.extend(['-i', shot+'-'+v+'.png'])
    filters = ['[0:v][1:v]hstack=inputs=2,pad=2208:670:0:58:color=0x101b26[a]',
               '[2:v][3:v]hstack=inputs=2,pad=2208:670:0:58:color=0x101b26[b]',
               '[a][b]vstack=inputs=2,pad=2208:1396:0:0:color=0x101b26']
    labels = [(24, 1352, 28, 'P35H   /   Позиции из C++   /   Сетка пола 1 м'),
              (1504, 1352, 28, 'Blender 4.3 Cycles   /   Студия вне UE')]
    for j, shot in enumerate(SHOTS):
        for i, v in enumerate(VERSIONS):
            a, b = table[shot+'-'+v][0], table[shot+'-'+v][1]
            gap = math.hypot(b['x']-a['x'], b['y']-a['y'])
            who = 'Царёв' if a['lead'] == 0 else 'Утюг'
            label = 'До' if not i else 'После'
            text = f"{label}   /   Ведёт {who}   ·   {a['time']:.2f} с"
            labels.append((24+i*WIDTH, 12+j*670, 31, text.replace('.', ',')))
            labels.append((735+i*WIDTH, 14+j*670, 27, f'Между героями {gap:.2f} м'.replace('.', ',')))
    suffix = ''.join(f",drawtext=font=DejaVu Sans:fontsize={size}:fontcolor=white:x={x}:y={y}:text='{text}'"
                     for x, y, size, text in labels)
    subprocess.run(command+['-filter_complex', ';'.join(filters)+suffix, '-frames:v', '1',
                            '-q:v', '2', '-threads', '1', 'Follow.jpg'], cwd=out, check=True)


def footwear(args, table):
    # Profile at the second mark. Match X/Y and keep Z unchanged. The two
    # samples come from a single leading actor and differ only in sole height.
    names = ['utug-'+v for v in VERSIONS]
    feet = [np.fromfile(args.out/(tag+'-utug.bin'), '<f4', offset=4).reshape(-1, 6)[:, :3]
            for tag in names]
    if not np.allclose(feet[0][:, :2], feet[1][:, :2], atol=.0002):
        raise ValueError('leader translated horizontally')
    low = [10*float(points[:, 2].min()) for points in feet]
    points = feet[0][feet[0][:, 2] < 18]*.01
    center = (points.min(axis=0)+points.max(axis=0))*.5
    layout = Vector((-center[1], -center[0], 0)), 85., -1.6
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    graph = '[0:v][1:v]hstack=inputs=2,pad=2208:728:0:58:color=0x101b26'
    for i, name in enumerate(names):
        if not args.board_only:
            draw(args, name, layout)
        command.extend(['-i', 'shoes-'+name+'.png'])
        label = 'После' if i else 'До'
        h = low[i] if abs(low[i]) >= .005 else 0.
        title = f"{label}   /   Нижняя точка обуви   {h:.2f} мм".replace('.', ',')
        graph += f",drawtext=font=DejaVu Sans:fontsize=30:fontcolor=white:x={24+i*WIDTH}:y=13:text='{title}'"
    t = f"{table[names[0]][1]['time']:.2f}".replace('.', ',')
    graph += f",drawtext=font=DejaVu Sans:fontsize=28:fontcolor=white:x=24:y=684:text='Утюг   /   {t} с   /   Поза P35H из C++'"
    graph += ",drawtext=font=DejaVu Sans:fontsize=28:fontcolor=white:x=1504:y=684:text='Blender 4.3 Cycles   /   Студия вне UE'"
    subprocess.run(command+['-filter_complex', graph, '-frames:v', '1', '-q:v', '2', '-threads', '1',
                            'Footing.jpg'], cwd=args.out, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--shoes', action='store_true')
    cli.add_argument('--board-only', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if options.shoes:
        footwear(options, load_table(options.out))
    elif not options.board_only:
        for role in SHOTS:
            camera = frame(options.out, role)
            print(role, 'camera', camera, flush=True)
            for version in VERSIONS:
                draw(options, role+'-'+version, camera)
    if not options.shoes:
        board(options.out, load_table(options.out))
