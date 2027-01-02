"""№79. Сопоставление ухода за врачом, вариант 1 HaltReview. Из unreal/:
c++ -std=c++20 -O1 -IOLD -ISource/Posadka35 Tests/HaltExitView.cpp -o before
c++ -std=c++20 -O1 -ISource/Posadka35 Tests/HaltExitView.cpp -o after
PYTHONPATH=../tools/unreal python -B Tests/HaltExitView.py track before DATA UTUG pre.mp4
PYTHONPATH=../tools/unreal python -B Tests/HaltExitView.py track after DATA UTUG post.mp4
PYTHONPATH=../tools/unreal python -B Tests/HaltExitView.py compare pre.mp4 post.mp4 HaltExit.mp4 [--pcm steps.pcm]
Для монтажа C++ добавьте --cuts при запуске track.
python -B Tests/HaltExitView.py film story.mp4 steps.pcm plan1.csv Scene.mp4
Для руки у ручки добавьте --lever в track и compare.
Для отвода руки добавьте --release в track и compare.
Для подхода к койке добавьте --entry в track и compare без звука.
Для прохода за порог добавьте --door при каждом вызове.
Для передачи билета добавьте --paper при каждом вызове. В этом режиме
берутся первые 4 с After, звук из HaltSound --ticket, субтитры из plan1.csv.
Каталог OLD берётся из f080f6b для билета или 82a27b4 для выхода.
Полный запуск в HaltRescue.sh с VIEWS=1.
"""
import argparse
import csv
from itertools import groupby
from math import radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy

from DeskStrikeView import prop, stream
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import Reader, op, point, surface


def setup(args, command, *, outfit=None):
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = (536, 224) if args.cuts else (434, 324)
    scene.camera.data.clip_start = .01
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.cycles.max_bounces = 2
    scene.view_settings.exposure = .55
    scene.world.color = (.07, .09, .145)
    for obj in list(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    count = int(subprocess.check_output([*command, '--lamps']))
    lamps = [op('Свет', bpy.data.lights.new('Лампа', 'POINT')) for _ in range(count)]
    material = surface(1, Reader(args.data).rows[1], args.data)
    props = []
    for piece in range(int(subprocess.check_output([*command, '--count']))):
        name = f'P35M_{piece}'
        prop(command, piece, name, material)
        props.append(scene.objects[name])
    actors = [meshes(args.data), meshes(Source(args.utug, 'utug'), outfit)]
    return scene, props, lamps, actors


def transform(obj, values, i, pitch=0.):
    obj.location = point(values[i:i+3])
    obj.rotation_euler = (0., -radians(pitch), -radians(values[i+3]))


def pose(src, scene, props, lamps, actors):
    row = list(map(float, src.readline().split()))
    if len(row) != 9+6*len(props)+7*len(lamps)+4*len(actors):
        raise ValueError('Неверный кадр №79')
    i = 9
    for obj in props:
        transform(obj, row, i, row[i+4])
        obj.hide_render = not row[i+5]
        i += 6
    for lamp in lamps:
        lamp.location = point(row[i:i+3])
        lamp.data.color = row[i+3:i+6]
        lamp.data.energy, lamp.data.shadow_soft_size = row[i+6]/9., .07
        i += 7
    for parts in actors:
        size = 4 + 24*sum(n for _, n in parts)
        frame = src.read(size)
        if len(frame) != size:
            raise ValueError('Неполный кадр WALK')
        apply(parts, frame)
        for mesh, _ in parts:
            if mesh is not None:
                transform(scene.objects[mesh.name], row, i)
        i += 4
    return int(row[0]), row[2:9]


def camera(scene, eye, target, angle):
    aim(scene.camera, point(eye), point(target))
    scene.camera.data.angle = radians(angle)


# В режиме --door берём каждый восьмой такт C++ из середины прохода.
def span(args):
    if args.lever:
        return range(888, 1080, 8), '15/1'
    if args.release:
        return range(280, 560, 8), '15/1'
    if args.entry:
        return range(232, 424, 8), '15/1'
    if args.paper:
        return range(0, 480, 8), '15/1'
    return (range(888, 1608, 8), '15/1') if args.door else (range(452, 1860, 16), '15/2')


def track(args):
    ticks, rate = span(args)
    if args.tick is not None:
        ticks = [args.tick]
    command = [args.exe.resolve(), args.data, args.utug, str(ticks[0]), str(ticks[-1])]
    scene, props, lamps, actors = setup(args, command)
    if args.entry:
        command.append('--entry')
    elif args.paper:
        command.append('--paper')
    elif args.door or args.release or args.lever:
        command.append('--door')
    encoder = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', rate,
               '-vcodec', 'png', '-i', 'pipe:0', '-an', '-threads', '2']
    if args.tick is None:
        encoder.extend(['-c:v', 'libx264', '-crf', '14', '-pix_fmt', 'yuv420p'])
    else:
        encoder.extend(['-frames:v', '1', '-q:v', '2'])
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder, stream(command) as src, \
            subprocess.Popen([*encoder, args.out], stdin=subprocess.PIPE) as proc:
        path = Path(folder).resolve()/'frame.png'
        scene.render.filepath = str(path)
        for expected in ticks:
            tick, lens = pose(src, scene, props, lamps, actors)
            if tick != expected:
                raise ValueError('Несовпадение тактов')
            if args.cuts:
                camera(scene, lens[:3], lens[3:6], lens[6])
            elif args.lever:
                camera(scene, (277, -92, 150), (267, 28, 125), 63)
            elif args.release:
                camera(scene, (138, 0, 157), (9, -28, 116), 63)
            elif args.entry:
                camera(scene, (83, 1, 158), (23, -26, 87), 49)
            elif args.paper:
                # Сверху виден и старый билет на матрасе за ногами Антона.
                camera(scene, (53, 10, 201), (22, 9, 94), 59)
            elif args.door:
                if tick < 1022:
                    camera(scene, (229, -45, 121), (282, 22, 101), 45)
                else:
                    camera(scene, (119, -34, 136), (300, 44, 102), 66)
            else:
                camera(scene, (-119, -195, 189), (36, -85, 79), 85)
            bpy.ops.render.render(write_still=True)
            proc.stdin.write(path.read_bytes())
            path.unlink()
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, encoder)


def encode(args):
    ticks, rate = span(args)
    film = hasattr(args, 'plan')
    sources = [args.story] if film else [args.before, args.after]
    inputs = []
    for path in sources:
        inputs.extend(['-i', path])
        check = subprocess.check_output(['ffprobe', '-v', 'error', '-select_streams', 'v:0',
                                         '-show_entries', 'stream=nb_frames,r_frame_rate',
                                         '-of', 'default=nw=1', path], text=True)
        props = dict(row.split('=', 1) for row in check.splitlines())
        if props.get('r_frame_rate') != rate or props.get('nb_frames') != str(len(ticks)):
            raise ValueError(f'Несовпадение длины или частоты кадров {path}')
    audio = ['-an']
    label = 'Blender 4.3 Cycles вне UE'
    if args.pcm:
        # 400 стереопар на такт. Отсчёт от начала After у билета,
        # от начала Source у прохода за порог.
        samples = 48000//120
        start, end = ticks.start*samples, ticks.stop*samples
        duration = 480 if args.paper else 1860
        if args.pcm.stat().st_size != duration*samples*4:
            mode = '--ticket' if args.paper else '--steps'
            raise ValueError(f'Нужен вывод HaltSound {mode}, стерео s16le 48 кГц')
        length = len(ticks)*ticks.step*samples
        inputs.extend(['-f', 's16le', '-ar', '48000', '-ac', '2', '-i', args.pcm])
        audio = ['-map', f'{len(sources)}:a:0', '-af', f'atrim=start_sample={start}:end_sample={end},'
                 f'asetpts=PTS-STARTPTS,apad=whole_len={length}', '-c:a', 'aac', '-b:a', '64k']
        label = 'Blender 4.3 Cycles  ·  Звук C++ вне UE'
    filters = film_filters(args.plan, ticks, args.paper) if film else pair_filters(label, ticks, args.paper, args.entry, args.release, args.lever)
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', *inputs,
                    '-filter_complex', ','.join(filters)+'[video]', '-map', '[video]', *audio,
                    '-c:v', 'libx264', '-crf', '22' if film else '19',
                    '-threads', '2', '-pix_fmt', 'yuv420p', '-movie_timescale', '48000',
                    '-video_track_timescale', '48000', '-movflags', '+faststart', args.out], check=True)


def pair_filters(label, ticks, paper, entry, release, lever):
    action = 'У койки Антона' if entry else 'Передача билета' if paper else 'Царёв идёт за врачом'
    if release:
        action = 'Я за врачом'
    if lever:
        action = 'У двери'
    filters = ['[0:v][1:v]hstack=inputs=2', 'pad=iw:ih+78:0:38:0x101c28',
               'drawbox=x=iw/2-1:y=0:w=2:h=ih-40:c=0x101c28:t=fill']
    for x, y, color, title in (
            (16, 9, '0xffc589', 'До'), ('w/2+16', 9, '0x78e1c5', 'После'),
            (16, 'h-29', 'white', f'№79    /    {action}'),
            ('w-tw-16', 'h-29', '0xbad1df', label)):
        filters.append(f"drawtext=font=DejaVu Sans:fontsize=17:fontcolor={color}:x={x}:y={y}:text='{title}'")
    for i, tick in enumerate(ticks):
        title = f'{tick/120:.2f} с'.replace('.', ',')
        filters.append(f"drawtext=font=DejaVu Sans:fontsize=16:fontcolor=white:x=(w-tw)/2:y=h-29:"
                       f"text='{title}':enable='eq(n,{i})'")
    return filters


def film_filters(plan, ticks, paper):
    with plan.open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    phase = '6' if paper else '4'
    start = next(i for i, r in enumerate(rows) if r['phase'] == phase)
    if paper and (start != 1680+1860 or any(rows[start+t]['phase'] != phase or
                                            rows[start+t]['pick'] != '1' or
                                            rows[start+t]['caught'] != '1' for t in ticks)):
        raise ValueError('Нужен первый вариант HaltExport с передачей билета на 29,5 с')
    filters = ['[0:v]pad=iw:ih+68:0:28:0x101c28',
               "drawtext=font=DejaVu Sans:fontsize=13:fontcolor=0xbad1df:x=(w-tw)/2:y=5:"
               "text='№79    /    Монтаж C++    /    Blender вне UE    /    Шумы без речи'"]
    captions = [(rows[start+t]['speaker'], rows[start+t]['line']) for t in ticks]
    first = 0
    for (speaker, text), group in groupby(captions):
        end = first + len(list(group))
        if speaker:
            caption = f"{speaker}    {text}"
            if any(c in caption for c in "'%:"):
                raise ValueError("Нужен безопасный текст для drawtext")
            filters.append(f"drawtext=font=DejaVu Sans:fontsize=17:fontcolor=white:x=(w-tw)/2:y=h-29:"
                           f"text='{caption}':enable='between(n,{first},{end-1})'")
        first = end
    return filters


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(required=True)
    render = modes.add_parser('track')
    for field in ('exe', 'data', 'utug', 'out'):
        render.add_argument(field, type=Path)
    render.add_argument('--samples', type=int, default=4)
    render.add_argument('--tick', type=int, help='Отдельный JPEG, такт от начала Entry, Source или After (--paper) при 120 Гц')
    render.add_argument('--cuts', action='store_true', help='Камеры и углы обзора из C++')
    render.set_defaults(run=track)
    pair = modes.add_parser('compare')
    for field in ('before', 'after', 'out'):
        pair.add_argument(field, type=Path)
    pair.add_argument('--pcm', type=Path, help='Шумы C++ от начала выбранной фазы, стерео s16le 48 кГц')
    pair.set_defaults(run=encode)
    film = modes.add_parser('film')
    for field in ('story', 'pcm', 'plan', 'out'):
        film.add_argument(field, type=Path)
    film.set_defaults(run=encode, entry=False, release=False, lever=False)
    for mode in (render, pair, film):
        scope = mode.add_mutually_exclusive_group()
        scope.add_argument('--door', action='store_true', help='6 секунд у порога, 15 кадров/с')
        scope.add_argument('--paper', action='store_true', help='4 секунды передачи билета, 15 кадров/с')
        if mode is not film:
            scope.add_argument('--lever', action='store_true', help='Нажим и отпускание ручки, 15 кадров/с')
            scope.add_argument('--release', action='store_true', help='Отвод руки и первый шаг, 15 кадров/с')
            scope.add_argument('--entry', action='store_true', help='Подход к койке, 15 кадров/с')
    options = parser.parse_args()
    if options.entry and getattr(options, 'pcm', None):
        parser.error('Для --entry сравниваем только движение')
    options.run(options)
