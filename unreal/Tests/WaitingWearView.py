"""Six C++ gestures on P35W wardrobe meshes. From unreal/ with bpy 4.3 and
FFmpeg with drawtext and DejaVu Sans. WEAR is the directory containing
hero/1/body.wear, hero/1/body.png, hero/1/body_n.png and the other five sets.

c++ -std=c++20 -O2 Tests/WaitingWear.cpp -o pose
python Tests/WaitingWearView.py DATA WEAR OUT --utug UTUGDATA --pose ./pose

The six panels compare gesture weights 0 and 1 on the exact same gait tick.
Add --detail utug:3 to frame a single gesture more closely. With --detail,
--before OLD_WEAR compares two bakes at full gesture weight instead. An
optional --old-pose OLD_EXE also supports comparison of two C++ solvers.
For the wrist use --detail hero:1 --before OLD_WEAR --samples 24.
For both elbows use --detail hero:3 (or utug:3) --before OLD_WEAR
--old-pose OLD_EXE. Both columns use the hand-rubbing beat at 1.40 s.
Use --sheet to reassemble the corresponding saved PNGs without Blender.
"""
import argparse
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent))
from WaitingView import scene_for
from WardrobeView import Costume, ROLES


# Each take is an independent action of the newly controlled lead.
TAKES = {
    'hero:1': (0, 1.4), 'hero:2': (4, 1.24), 'hero:3': (3, 1.42),
    'utug:1': (1, 1.35), 'utug:2': (2, 1.5), 'utug:3': (5, 1.6),
}
ACTION = {
    0: 'Смотрит на запястье', 1: 'Растирает ладони', 2: 'Разминает плечо',
    3: 'Стряхивает пыль с рубашки', 4: 'Отбивает ритм', 5: 'Смахивает дождь с волос',
}


def take_for(args, key):
    # Compare the two long sleeves in the same two-handed action. This
    # isolates the elbow clearance change visible on both sides of the chest.
    if args.compare and key.endswith(':3'):
        return 1, 1.4
    return TAKES[key]


def frame(args, key, side):
    prefix = args.stem if args.detail else args.stem+'-'+key.replace(':', '-')
    return args.out/f'{prefix}-{side}.png'


def render(args, key, side):
    import bpy
    import CarryView as studio

    role, slot = key.split(':')
    beat, seconds = take_for(args, key)
    baseline = not side and args.compare
    wear = args.before if baseline and args.before else args.wear
    solver = args.old_pose if baseline and args.old_pose else args.pose
    src = Costume(SimpleNamespace(data=args.data, role=role, utug=args.utug, out=wear), int(slot))
    scene = scene_for(args, args.width, args.height)
    studio.studio()
    if args.detail == 'hero:1' and args.compare:
        # Centre the exposed wrist in the time-check gesture. Neither
        # garment bounds nor the position of the edited seam drive the lens.
        studio.aim(scene.camera, (1.58, -.29, 1.56), (.334, .042, 1.24))
        scene.camera.data.lens = 107.
    elif args.compare and key.endswith(':3'):
        studio.aim(scene.camera, (2.20, -.14, 1.35), (.1, 0., 1.12))
        scene.camera.data.lens = 94.
    elif args.detail:
        z = 1.44 if beat == 5 and args.compare else 1.23
        studio.aim(scene.camera, (3.1, -.69, z+.24), (.14, 0., z))
        scene.camera.data.lens = 118. if args.compare else 87.
    else:
        studio.aim(scene.camera, (3.15, -.72, 1.49), (.018, 0., 1.23))
        scene.camera.data.lens = 92.
    with TemporaryDirectory(dir=args.out) as tmp:
        path = Path(tmp)/'pose.bin'
        subprocess.run([str(solver.resolve()), str(args.data), str(args.utug or args.data),
                        str(wear), str(path), str(beat), '1', str(ROLES[role][0]),
                        str(seconds), slot, '1' if args.compare else str(side)], check=True)
        studio.actor(src, path, role)
    scene.render.filepath = str(frame(args, key, side).resolve())
    bpy.ops.render.render(write_still=True)


def sheet(args):
    margin, gap, seam, top, footer = 24, 22, 4, 100, 86
    cols = 1 if args.detail else 3
    pair = args.width*2+seam
    width = 2*margin+cols*pair+(cols-1)*gap
    height = top+(len(args.keys)//cols)*(args.height+footer)
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    layers = [f'color=c=0x101a24:s={width}x{height}:d=1[base]']
    prev = 'base'
    labels = [
        (margin, 15, 34, 'white', 'Одежда в движении'),
        ('w-text_w-24', 21, 24, '0xbcd2df', 'Blender Cycles   /   P35W   /   позы C++   /   вне UE'),
        (margin, 61, 23, '0x83e2ce', 'Слева до правки, справа после' if args.compare
         else 'В каждой паре слева покой, справа жест'),
        ('w-text_w-24', 61, 23, '0xe5f7fe', 'Камера и свет одинаковы'),
    ]
    for index, key in enumerate(args.keys):
        row, col = divmod(index, cols)
        left, top_y = margin+col*(pair+gap), top+row*(args.height+footer)
        for side in (0, 1):
            path = frame(args, key, side)
            with path.open('rb') as f:
                header = f.read(24)
            if (header[:8] != b'\x89PNG\r\n\x1a\n'
                    or struct.unpack_from('>II', header, 16) != (args.width, args.height)):
                raise ValueError(f'Expected a {args.width}x{args.height} render in {path}')
            command += ['-i', str(path)]
            i = index*2+side
            x = left+side*(args.width+seam)
            layers.append(f'[{prev}][{i}:v]overlay={x}:{top_y}:format=rgb:shortest=1[p{i}]')
            prev = 'p'+str(i)
        role, slot = key.split(':')
        _, actor, clothes = ROLES[role]
        beat, seconds = take_for(args, key)
        y = top_y+args.height
        labels.extend([
            (left, y+12, 25, 'white', f'{actor}   /   {clothes[int(slot)]}'),
            (left, y+46, 22, '0xbcd2df', ACTION[beat]),
            (f'{left+pair}-text_w', y+12, 23, '0x83e2ce', f'{seconds:g} с'.replace('.', ',')),
        ])
    labels_filter = ','.join(
        f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{title}'"
        for x, y, size, color, title in labels)
    layers.append(f'[{prev}]'+labels_filter)
    subprocess.run(command+['-filter_complex_threads', '1', '-filter_complex', ';'.join(layers),
                            '-frames:v', '1', '-threads', '1', '-pix_fmt', 'yuvj444p', '-q:v', '2',
                            str(args.out/(args.stem+'.jpg'))], check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'wear', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--pose', type=Path)
    cli.add_argument('--old-pose', type=Path)
    cli.add_argument('--before', type=Path)
    cli.add_argument('--detail', choices=TAKES)
    cli.add_argument('--sheet', action='store_true')
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--threads', type=int, default=3)
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    options.compare = bool(options.before or options.old_pose)
    if options.compare and not options.detail:
        cli.error('Use --detail to select the changed garment')
    options.keys = [options.detail] if options.detail else list(TAKES)
    options.width, options.height = (680, 756) if options.detail else (326, 410)
    if options.compare and (options.detail == 'hero:1' or options.detail.endswith(':3')):
        options.width, options.height = 760, 476
    options.stem = 'WaitingWear'
    if options.detail:
        options.stem += ('Fix-' if options.compare else 'Detail-')+options.detail.replace(':', '-')
    if not options.sheet:
        if not options.pose:
            cli.error('Supply --pose with the compiled Tests/WaitingWear.cpp executable')
        options.out.mkdir(parents=True, exist_ok=True)
        for take in options.keys:
            for column in (0, 1):
                render(options, take, column)
    sheet(options)
