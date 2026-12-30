"""«Голос за стеклом». Кадры C++ в салоне 2114, Blender 4.3 Cycles вне UE.
Из unreal/ с bpy и доступом к ../tools/unreal
  python -B Tests/VerseView.py render OUT --export OUT/VerseFrame --car PANELS
  python -B Tests/VerseView.py render OUT --export OUT/VerseFrame --car PANELS --fps 12 --samples 3
  python -B Tests/VerseView.py sheet OUT  # Pillow и DejaVu Sans, без bpy
  ffmpeg -framerate 12 -i OUT/frame-%04d.png -c:v libx264 -pix_fmt yuv420p -crf 24 OUT/Verse.mp4
Кадры ролика без звука. Для камеры в салоне передать --camera inside.
Свет студийный. Уличная камера и резервный план сравниваются отдельно.
"""
import argparse
import csv
import json
from math import radians, tan
from pathlib import Path
import subprocess


TIMES = (23/24, 100/24, 174/24)


def render(args):
    import bpy
    import numpy as np
    from mathutils import Matrix, Vector
    from DuoPoseView import Source, studio
    from RoofSlideView import Reader, laminate, op, point, setup

    scene = setup(args.samples, 1)
    scene.render.threads = args.threads
    scene.render.resolution_x = args.width
    scene.render.resolution_y = 2*round(args.width/4.78)
    scene.camera.data.clip_start = .015
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.cycles.max_bounces = 5
    scene.world.color = (.115, .16, .24)
    for pos, watts, diameter, tint in (
            ((12., 8., 105.), 1.25, .34, (.74, .85, 1.)),
            ((27., -33., 108.), 2.95, .36, (1., .81, .61)),
            ((-12., -124., 121.), 37., .67, (.63, .79, 1.))):
        source = bpy.data.lights.new('Fill', 'AREA')
        source.energy, source.size, source.color = watts, diameter, tint
        studio.aim(op('Fill', source), point(pos), point((-21., -35., 106.)))

    car = args.car.resolve()
    info = json.loads((car/'lineup.json').read_bytes())
    if info['source'] != 3 or info['variant'] != 3 or len(info['hubs']) != 4:
        raise ValueError('Expected 2114 panels from Coachwork.cpp')
    reader = Reader(args.data)
    for i in range(15):
        reader.place(str(car/f'torp_{i}'), (0., 0., 0.))
    for tag, hub in zip(('fl', 'fr', 'rl', 'rr'), info['hubs']):
        reader.place('torp_wheel_'+tag, point(hub))
    reader.place('saray_steering', point(info['steeringOffset']))
    laminate(reader.materials[2], reader.rows[2]['opacity'])
    hero = studio.hero_preview
    meshes = {}

    def create(name, mesh):
        meshes[name] = mesh
        return op('hero_'+name, mesh)

    def pose(path):
        if not meshes:
            # CAR1 включает очки. В файле уже учтено смещение водительского сиденья.
            hero.place(Source(args.data, 'hero'), path, Vector((.24, -.36, -.245)),
                       Matrix.Identity(3), (0., 0., 0., 0.), create)
            return
        with path.open('rb') as stream:
            if stream.read(4) != b'CAR1':
                raise ValueError('Expected Tsarev at the wheel')
            for name in hero.LAYERS:
                mesh = meshes[name]
                n = len(mesh.vertices)
                data = np.fromfile(stream, '<f4', n*6).reshape(n, 6)
                mesh.vertices.foreach_set('co', (data[:, :3]*hero.AXIS*.01).ravel())
                mesh.update()
                mesh.normals_split_custom_set_from_vertices(data[:, 3:]*hero.AXIS)
            if stream.read(1):
                raise ValueError('Unexpected vertex data')

    times = [i/args.fps for i in range(8*args.fps)] if args.fps else args.seconds
    stills = []
    for index, t in enumerate(times):
        command = [args.export.resolve(), args.data, args.out, str(t)]
        subprocess.run(command+(['after'] if args.fps else []), check=True)
        with (args.out/'Verse.csv').open(encoding='utf-8') as f:
            record, = csv.DictReader(f)
        x, y, z, ax, ay, az, fov = [float(record[k]) for k in ('x','y','z','ax','ay','az','fov')]
        # Второй ракурс APosadkaMode::UpdateVerse, когда за внешней камерой стена.
        # Это отдельная проверка резервного плана без луча из UE.
        inside = args.camera == 'inside' or (args.camera == 'both' and index > 0)
        stills.append((record['t'], 'inside' if inside else 'driver', record['line']))
        if inside:
            x, y, z, ax, ay, az, fov = 20., 0., 113., -27., -36., 113., 65.
        studio.aim(scene.camera, point((x,y,z)), point((ax,ay,az)))
        scene.camera.data.lens = 18 / tan(radians(fov/2))
        for stage in (('after',) if args.fps else ('before','after')):
            pose(args.out/(stage+'.bin'))
            key = f'frame-{index:04}' if args.fps else f'verse-{index}-{stage}'
            scene.render.filepath = str((args.out/(key+'.png')).resolve())
            bpy.ops.render.render(write_still=True)
    with (args.out/('movie.csv' if args.fps else 'stills.csv')).open('w', encoding='utf-8', newline='') as fp:
        table = csv.writer(fp, lineterminator='\n')
        table.writerow(['t', 'camera', 'line'])
        table.writerows(stills)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    with (args.out/'stills.csv').open(encoding='utf-8') as stream:
        shots = list(csv.DictReader(stream))
    pad, gap, y, caption = 24, 16, 134, 53
    with Image.open(args.out/'verse-0-before.png') as first:
        width, height = first.size
    board = Image.new('RGB', (2*(pad+width)+gap, y+len(shots)*(height+caption)+55), '#101923')
    draw = ImageDraw.Draw(board)
    white, soft, green = '#f2f7fa', '#bdcddc', '#8fe4cd'

    def label(x, y, body, size, color=white, bold=False, anchor='lm'):
        face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), body, font=ImageFont.truetype(face, size), fill=color, anchor=anchor)

    label(pad, 42, '04   /   Голос за стеклом', 39, bold=True)
    label(board.width-pad, 42, 'Царёв    ·    ВАЗ-2114    /    Blender 4.3 Cycles    ·    вне UE', 27, soft, anchor='rm')
    label(pad, 101, 'ДО     /     Лицо в покое', 28, soft, True)
    label(pad+width+gap, 101, 'ПОСЛЕ     /     Мимика во время записи', 28, green, True)
    for i, shot in enumerate(shots):
        for j, stage in enumerate(('before', 'after')):
            with Image.open(args.out/f'verse-{i}-{stage}.png') as frame:
                if frame.size != (width, height):
                    raise ValueError('Different frame sizes')
                board.paste(frame, (pad+j*(width+gap), y))
        y += height
        t = f"{float(shot['t']):.3f}".replace('.', ',')
        view = 'У бокового окна' if shot['camera'] == 'driver' else 'В салоне    ·    резервный ракурс'
        label(pad, y+24, f'{t} с     /     {view}', 24, soft)
        label(pad+width+gap, y+24, f"«{shot['line']}»" if shot['line'] else 'Пауза', 25)
        y += caption
    label(pad, y+19, 'Сетки P35H и P35M, позы из C++. В каждой паре совпадают время, камера и студийное освещение.', 23, soft)
    board.save(args.out/'Verse.jpg', quality=91, subsampling=0)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('render', 'sheet'))
    parser.add_argument('out', type=Path)
    parser.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    parser.add_argument('--export', type=Path, default=Path('VerseFrame'))
    parser.add_argument('--car', type=Path, default=Path('Saved/Torp'))
    parser.add_argument('--camera', choices=('driver','inside','both'))
    parser.add_argument('--samples', type=int, default=10)
    parser.add_argument('--threads', type=int, default=3)
    parser.add_argument('--width', type=int, default=1060)
    parser.add_argument('--seconds', type=float, nargs='+', default=TIMES)
    parser.add_argument('--fps', type=int, default=0)
    options = parser.parse_args()
    if options.camera is None:
        options.camera = 'driver' if options.fps else 'both'
    options.out.mkdir(parents=True, exist_ok=True)
    if options.mode == 'render':
        render(options)
    else:
        sheet(options)
