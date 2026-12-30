"""Two waiting gestures at matching gait times. Run in unreal/ with bpy 4.3
and FFmpeg with drawtext and DejaVu Sans.

c++ -std=c++20 -O2 Tests/WaitingPose.cpp -o pose
python Tests/WaitingView.py DATA OUT --utug UTUGDATA --pose ./pose

Only the C++ gesture blend changes between columns. Lighting, camera,
sampling seed and P35H source geometry stay fixed. --frame 0..3 draws
one image, --sheet assembles the saved PNGs without starting Blender.
Use --clip --samples 4 to produce a silent 5 s side-by-side acting test
instead, with ffmpeg/libx264 and ffprobe installed.
"""
import argparse
import json
import time
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory


WIDTH, HEIGHT = 560, 694
ROWS = (
    ('hero', 4, 1.24, 'Царёв', 'Отбивает ритм'),
    ('utug', 5, 1.60, 'Утюг', 'Смахивает дождь с волос'),
)


def frame_path(out, frame):
    return out / f'waiting-{frame}.png'


def export(args, pose, row, seconds, blend):
    role, beat, _, _, _ = ROWS[row]
    utug = args.utug or args.data
    subprocess.run([str(args.pose.resolve()), str(args.data), str(utug), str(pose),
                    str(beat), '1', str(int(role == 'utug')), str(seconds), str(blend)],
                   check=True)


def scene_for(args, width, height):
    import bpy

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = width, height
    scene.render.resolution_percentage = 100
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = True
    return scene


def render(args, frame):
    import bpy
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from DuoPoseView import Source, studio

    row, blend = divmod(frame, 2)
    role, _, seconds, _, _ = ROWS[row]
    utug = args.utug or args.data
    src = Source(utug if role == 'utug' else args.data, role)
    scene = scene_for(args, WIDTH, HEIGHT)
    studio.studio()
    studio.aim(scene.camera, (3.15, -.72, 1.49), (.018, 0., 1.23))
    scene.camera.data.lens = 92.
    # Same active actor, clock and base pose. Keep one WALK stream at a time.
    with TemporaryDirectory(dir=args.out) as scratch:
        pose = Path(scratch)/'pose.bin'
        export(args, pose, row, seconds, blend)
        studio.actor(src, pose, role)
    scene.render.filepath = str(frame_path(args.out, frame).resolve())
    bpy.ops.render.render(write_still=True)


def clip(args):
    import bpy
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from DuoPoseView import Source, studio
    from CarryWalkClip import update_pose

    # Independent lead takes in a single studio, both at the same clock.
    width, height, fps, duration = 720, 480, 12, 5
    scene = scene_for(args, width, height)
    scene.render.use_persistent_data = True
    scene.cycles.max_bounces = 3
    scene.cycles.denoising_prefilter = 'FAST'
    scene.cycles.denoising_quality = 'BALANCED'
    studio.studio()
    studio.aim(scene.camera, (4.2, -.24, 1.52), (.02, 0., 1.25))
    scene.camera.data.lens = 80.
    labels = [(16, 11, 22, 'white', 'Пока тебя не было'),
              ('w-text_w-16', 14, 17, '0xbcd2df', 'Blender Cycles   /   позы C++   /   вне UE')]
    for i, (_, _, _, actor, action) in enumerate(ROWS):
        labels.append((f'{width//4+i*width//2}-text_w/2', height+56, 17, '0x83e2ce',
                       f'{actor}   ·   {action}'))
    filters = [f'pad={width}:{height+88}:0:44:color=0x101a24']
    filters.extend(f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{s}'"
                   for x, y, size, color, s in labels)
    dest = args.out/'Waiting.mp4'
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'image2pipe',
           '-framerate', str(fps), '-vcodec', 'png', '-i', 'pipe:0', '-an',
           '-vf', ','.join(filters), '-c:v', 'libx264', '-threads', '1', '-preset', 'veryfast',
           '-crf', '15', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(dest)]
    start = time.monotonic()
    sizes = {}
    with TemporaryDirectory(dir=args.out.resolve()) as tmp, subprocess.Popen(cmd, stdin=subprocess.PIPE) as film:
        # One transient pose and one frame buffer, independent of clip duration.
        pose, image = Path(tmp)/'pose.bin', Path(tmp)/'frame.png'
        scene.render.filepath = str(image)
        scene.render.image_settings.compression = 5
        for frame in range(fps*duration):
            for row, (role, *_) in enumerate(ROWS):
                export(args, pose, row, frame/fps, 1)
                if frame == 0:
                    root = (args.utug or args.data) if role == 'utug' else args.data
                    studio.actor(Source(root, role), pose, role)
                    for obj in scene.objects:
                        if obj.name.startswith(role+'_'):
                            obj.location.y = (row-.5)*.92
                    sizes[role] = pose.stat().st_size
                else:
                    update_pose(role, pose, sizes[role])
                pose.unlink()
            bpy.ops.render.render(write_still=True)
            film.stdin.write(image.read_bytes())
            image.unlink()
            print(f'WAITING {frame+1}/{fps*duration} elapsed {time.monotonic()-start:.1f}s', flush=True)
        film.stdin.close()
        if film.wait():
            raise RuntimeError('Waiting clip encoding failed')
    streams = json.loads(subprocess.check_output([
        'ffprobe', '-v', 'error', '-of', 'json', '-show_entries',
        'stream=codec_type,width,height,nb_frames,duration', str(dest)]))['streams']
    if (len(streams) != 1 or streams[0]['codec_type'] != 'video'
            or streams[0]['width'] != width or streams[0]['height'] != height+88
            or int(streams[0]['nb_frames']) != fps*duration or float(streams[0]['duration']) != duration):
        raise ValueError('Unexpected stream in '+str(dest))


def sheet(out):
    margin, gap, top, caption = 24, 12, 116, 64
    width = 2*(margin+WIDTH)+gap
    height = top+len(ROWS)*(HEIGHT+caption)
    cmd = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    layers = [f'color=c=0x101a24:s={width}x{height}:d=1[base]']
    labels = [(margin, 18, 34, 'white', 'Пока тебя не было'),
              ('w-text_w-24', 25, 23, '0xbcd2df', 'Blender Cycles   /   позы C++   /   вне UE'),
              (margin, 72, 25, '0xbcd2df', 'До   /   Ожидание'),
              (margin+WIDTH+gap, 72, 25, '0x83e2ce', 'Во время жеста')]
    prev = 'base'
    for i in range(2*len(ROWS)):
        path = frame_path(out, i)
        with path.open('rb') as f:
            hdr = f.read(24)
        if hdr[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', hdr, 16) != (WIDTH, HEIGHT):
            raise ValueError(f'Expected a {WIDTH}x{HEIGHT} render in {path}')
        cmd += ['-i', str(path)]
        row, col = divmod(i, 2)
        x = margin+col*(WIDTH+gap)
        y = top+row*(HEIGHT+caption)
        layers.append(f'[{prev}][{i}:v]overlay={x}:{y}:format=rgb:shortest=1[p{i}]')
        prev = 'p'+str(i)
        _, _, seconds, actor, gesture = ROWS[row]
        stamp = f'{seconds:g} с'.replace('.', ',')
        labels.append((x, y+HEIGHT+15, 26, '0xe5f7fe', gesture if col else actor))
        if col:
            labels.append((f'{x+WIDTH}-text_w', y+HEIGHT+16, 24, '0x83e2ce', stamp))
    text = ','.join(f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{s}'"
                    for x, y, size, color, s in labels)
    layers.append(f'[{prev}]'+text)
    subprocess.run(cmd+['-filter_complex_threads', '1', '-filter_complex', ';'.join(layers),
                        '-frames:v', '1', '-threads', '1', '-pix_fmt', 'yuvj444p', '-q:v', '2',
                        str(out/'Waiting.jpg')], check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--pose', type=Path)
    cli.add_argument('--samples', type=int, default=24)
    cli.add_argument('--threads', type=int, default=3)
    mode = cli.add_mutually_exclusive_group()
    mode.add_argument('--frame', type=int, choices=range(2*len(ROWS)))
    mode.add_argument('--sheet', action='store_true')
    mode.add_argument('--clip', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if not options.sheet:
        if not options.pose:
            cli.error('Supply --pose with the compiled Tests/WaitingPose.cpp executable')
        options.out.mkdir(parents=True, exist_ok=True)
        if options.clip:
            clip(options)
            sys.exit(0)
        for n in range(2*len(ROWS)) if options.frame is None else [options.frame]:
            render(options, n)
    if options.frame is None:
        sheet(options.out)
