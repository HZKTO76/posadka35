"""Six studio shots from the C++ reunion test. From unreal/ with bpy 4.3,
ffmpeg (drawtext, DejaVu Sans) and both players' assets in DATA or UTUGDATA:

c++ -std=c++20 -O2 Tests/ReunionPose.cpp -o pose
python Tests/ReunionView.py DATA OUT --utug UTUGDATA --pose ./pose

Use --frame N for just one shot (0..5), --sheet to combine existing shots
without bpy, or omit both to run the full sequence. The camera, materials,
lighting and random seed are identical. Only C++ changes the actor pose.
"""
import argparse
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory


WIDTH, HEIGHT = 512, 646
SHOTS = (
    ('hero', 0, 0., 'Царёв  /  Исходная поза'),
    ('hero', 0, 1.4, 'Взгляд на запястье'),
    ('hero', 2, 1.4, 'Разминка плеча'),
    ('utug', 0, 0., 'Утюг  /  Исходная поза'),
    ('utug', 1, 1.4, 'Растирает ладони'),
    ('utug', 3, 1.4, 'Отряхивает пиджак'),
)


def frame_path(out, index):
    return out/f'reunion-{index}.png'


def render(args, index):
    import bpy
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from DuoPoseView import Source, studio

    role, beat, seconds, _ = SHOTS[index]
    utug = args.utug or args.data
    src = Source(utug if role == 'utug' else args.data, role)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = 100
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = not args.no_denoise
    studio.studio()
    studio.aim(scene.camera, (3.15, -.66, 1.46), (.018, 0., 1.22))
    scene.camera.data.lens = 94.
    with TemporaryDirectory(dir=args.out) as scratch:
        pose = Path(scratch)/'pose.bin'
        # The first gesture belongs to the newly controlled character.
        subprocess.run([str(args.pose.resolve()), str(args.data), str(utug), str(pose),
                        str(beat), '1', str(int(role == 'utug')), str(seconds)], check=True)
        studio.actor(src, pose, role)
    scene.render.filepath = str(frame_path(args.out, index).resolve())
    bpy.ops.render.render(write_still=True)


def sheet(out):
    margin, gap, top, caption = 24, 12, 80, 62
    width = 2*margin + 3*WIDTH + 2*gap
    height = top + 2*(HEIGHT+caption)
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    layers = [f'color=c=0x101a24:s={width}x{height}:d=1[base]']
    labels = [(margin, 20, 36, 'white', 'Два ключа   /   Встреча'),
              ('w-text_w-24', 27, 25, '0xbcd2df', 'Blender Cycles   /   позы C++   /   вне UE')]
    prev = 'base'
    for i, (_, _, seconds, title) in enumerate(SHOTS):
        path = frame_path(out, i)
        with path.open('rb') as f:
            hdr = f.read(24)
        if hdr[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', hdr, 16) != (WIDTH, HEIGHT):
            raise ValueError(f'Expected a {WIDTH}x{HEIGHT} render in {path}')
        command += ['-i', str(path)]
        row, col = divmod(i, 3)
        x = margin + col*(WIDTH+gap)
        y = top + row*(HEIGHT+caption)
        layers.append(f'[{prev}][{i}:v]overlay={x}:{y}:format=rgb:shortest=1[p{i}]')
        prev = 'p'+str(i)
        stamp = f'{seconds:g} с'.replace('.', ',')
        labels.append((x+6, y+HEIGHT+16, 25, '0xe5f7fe', title))
        labels.append((f'{x+WIDTH-6}-text_w', y+HEIGHT+16, 25, '0x83e2ce', stamp))
    text = ','.join(f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{s}'"
                    for x, y, size, color, s in labels)
    layers.append(f'[{prev}]'+text)
    subprocess.run(command+['-filter_complex_threads', '1', '-filter_complex', ';'.join(layers),
                            '-frames:v', '1', '-threads', '1', '-pix_fmt', 'yuvj444p', '-q:v', '2',
                            str(out/'Reunion.jpg')], check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--pose', type=Path)
    mode = cli.add_mutually_exclusive_group()
    mode.add_argument('--frame', type=int, choices=range(len(SHOTS)))
    mode.add_argument('--sheet', action='store_true')
    cli.add_argument('--samples', type=int, default=24)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--no-denoise', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if not options.sheet:
        if not options.pose:
            cli.error('Supply --pose with the compiled Tests/ReunionPose.cpp test executable')
        options.out.mkdir(parents=True, exist_ok=True)
        for n in range(len(SHOTS)) if options.frame is None else [options.frame]:
            render(options, n)
    if options.frame is None:
        sheet(options.out)
