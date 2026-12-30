"""Сравнение сцены у вокзала по строке photo из C++.
Из unreal/ с bpy 4.3 (render) и Pillow (sheet). Сетки готовят
Tests/Coachwork.cpp (torp 3), Tests/KharovskStation.cpp и экспорт шашки.
Одна запись на обе колонки. «До» моделируем, отключая только встречную
машину со всеми её деталями. Положение камер диагностическое, вне UE.
Координаты XY и курсы из трассы, высота и наклон по четырём ступицам.
Пример после экспорта города, панелей и шашки.
  python Tests/StationView.py render road.csv out --panels baked/3 --station city/After --sign taxi.p35
  python Tests/StationView.py sheet road.csv out
Крупный план номера отдельно через render с --views plate --stages after.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import sys


def snapshot(path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        row, = (r for r in csv.DictReader(stream) if r['tag'] == 'photo')

    if row['plate'] != '1':
        raise ValueError('Этот ракурс рассчитан на передний номер из StationRun')

    def pose(prefix):
        x, y, yaw = (float(row[prefix+'_'+key]) for key in ('x', 'y', 'yaw'))
        if not all(map(math.isfinite, (x, y, yaw))):
            raise ValueError(prefix)
        return x, -y, -yaw
    return pose('player'), pose('taxi')


VIEWS = {'street': 'Привокзальная улица', 'seat': 'С места пассажира',
         'zoom': 'Та же точка, длинный фокус'}
STAGES = ('before', 'after')


def render(args):
    import bpy
    from mathutils import Matrix, Vector
    sys.path.insert(0, str(Path('../tools/unreal').resolve()))
    from preview import Reader, lighting, point, op, settle
    from garage_materials import laminate

    player, taxi = snapshot(args.trace)
    info = json.loads((args.panels/'lineup.json').read_bytes())
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    model = world['vehicles'][3]
    if model['body'] != 'torp' or info['variant'] != 3 or len(info['hubs']) != 4:
        raise ValueError('Требуется штатная Читырка')
    for wheel, hub in zip(model['wheels'], info['hubs'], strict=True):
        wheel['position'] = hub

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = args.width, args.width*9//16
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 4
    scene.cycles.transparent_max_bounces = 12
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    camera = op('Station', bpy.data.cameras.new('Station'))
    scene.camera = camera
    camera.data.clip_start = .025
    camera.data.clip_end = 300.
    lighting(scene, True, Vector(), Matrix.Rotation(math.radians(121.), 3, 'Z'))
    sky = next(n for n in scene.world.node_tree.nodes if n.type == 'TEX_SKY')
    sky.sun_rotation = math.radians(160.)
    sky.sun_elevation = math.radians(24.)

    city = Reader(args.data)
    tile, = (tile for tile in world['tiles'] if tile['mesh'] == 'city_39')
    origin = point(tile['center'])
    road = city.place(str((args.station/'city_39').resolve()), (0., 0., 0.))
    city.place(str((args.station/'detail_39').resolve()), (0., 0., 0.))
    # Продолжение дороги за автобусной остановкой.
    extension, = (t for t in world['tiles'] if t['mesh'] == 'city_40')
    for kind in ('mesh', 'deco'):
        city.place(extension[kind], point(extension['center'])-origin)
    for section in (tile, extension):
        for group in section['foliage']:
            for x, y, z, angle, size in group['instances']:
                city.place(group['mesh'], point((x, y, z))-origin, -math.radians(angle), size)

    def car(pose, other):
        x, y, yaw = pose
        center = Vector((x, y, 0.))-origin
        axes = settle([road], model, center, Matrix.Rotation(yaw, 3, 'Z'), 5.)
        reader = Reader(args.data)
        if not other:
            for row in reader.rows:
                if row['type'] == 'Paint':
                    row['paintColor'] = [.31, .018, .013]
        objects = []

        def add(key, offset=(0., 0., 0.)):
            part = reader.place(str(key), center+axes@point(offset))
            part.rotation_euler = axes.to_euler()
            objects.append(part)
        for i in range(15):
            add((args.panels/f'torp_{i}').resolve())
        for wheel in model['wheels']:
            add(wheel['model'], wheel['position'])
        add('driver_torp')
        add('saray_steering', info['steeringOffset'])
        if other:
            add(args.sign.resolve().with_suffix(''))
        laminate(reader.materials[2], reader.rows[2]['opacity'])
        return center, axes, objects

    start, heading, _ = car(player, False)
    arrival, facing, extras = car(taxi, True)
    passenger = start + heading@point((-24., 36., 115.))
    # Поза фотографа и центр переднего номера из PosadkaStationLens.h.
    plate = arrival + facing@point((215., 0., 41.9))
    distance = (plate-passenger).length
    # Одинаковая оптическая ось в салоне, поле 4,4 м и 1,4 м на дистанции номера.
    views = {
        'street': (start+heading@Vector((-9., -7., 2.15)),
                   start+heading@Vector((5., 1.15, .90)), 43.),
        'seat': (passenger, plate, 32.),
        'zoom': (passenger, plate, 8.2*distance),
        'plate': (passenger, plate, 25.*distance),
    }
    # Координаты камер в системе UE для повтора, в метрах.
    def position(local):
        x, y, z = local+origin
        return x, -y, z

    for view in args.views:
        eye, aim, lens = views[view]
        camera.data.lens = lens
        # Сдвиг окна, чтобы крыша и колёса вошли целиком.
        camera.data.shift_y = .075 if view == 'zoom' else 0.
        camera.location = eye
        camera.rotation_euler = (aim-eye).to_track_quat('-Z', 'Y').to_euler()
        for stage in args.stages:
            for obj in extras:
                obj.hide_render = stage == 'before'
            scene.render.filepath = str((args.out/f'{view}-{stage}.png').resolve())
            bpy.ops.render.render(write_still=True)
            print(view, stage, 'eye', position(eye), 'aim', position(aim), 'lens', lens)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    player, taxi = snapshot(args.trace)
    gap = math.dist(player[:2], taxi[:2])
    w, h = 812, 457
    board = Image.new('RGB', (w*2+72, 120+len(VIEWS)*(h+50)+86), '#101720')
    draw = ImageDraw.Draw(board)

    def text(x, y, body, size=21, fill='#f0f6fc', bold=False, anchor='la'):
        face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), body, font=ImageFont.truetype(face, size), fill=fill, anchor=anchor)

    muted = '#b7c9d9'
    text(28, 18, 'Харовская    /    Две Читырки', 34, bold=True)
    text(board.width-28, 28, 'Blender Cycles    /    P35M + телеметрия C++    /    вне UE',
         22, muted, anchor='ra')
    text(28, 80, 'ДО    /    Встречная машина скрыта', 24, '#ffc99e', True)
    text(w+44, 80, 'ПОСЛЕ    /    Такси на встречной полосе', 24, '#88e8ce', True)
    y = 120
    for i, (key, caption) in enumerate(VIEWS.items(), 1):
        for j, stage in enumerate(STAGES):
            with Image.open(args.out/f'{key}-{stage}.png') as im:
                board.paste(im.resize((w, h), Image.Resampling.LANCZOS), (28+j*(w+16), y))
        y += h
        text(28, y+8, f'0{i}    /    {caption}', 21, bold=True)
        if i == 1:
            distance = f'{gap:.1f}'.replace('.', ',')
            text(board.width-28, y+8, 'Между центрами машин в плане    '+distance+' м',
                 21, muted, anchor='ra')
        y += 50
    text(28, y+3, 'Один момент и одинаковые камеры в каждой паре. Слева скрыто только такси. '
                    'Свет и ракурсы для проверки геометрии.', 20, muted)
    text(28, y+36, 'ВАЗ-2114    /    Сценарий с Царёвым за рулём    /    Штатные модели водителей    ·    '
                    'Картография © участники OpenStreetMap, ODbL 1.0', 19, muted)
    board.save(args.out/'Station.jpg', quality=94, subsampling=0)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mode', choices=('render', 'sheet'))
    p.add_argument('trace', type=Path)
    p.add_argument('out', type=Path)
    p.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    p.add_argument('--station', type=Path, default=Path('Saved/KharovskStation/After'))
    p.add_argument('--panels', type=Path, default=Path('Saved/Torp'))
    p.add_argument('--sign', type=Path)
    p.add_argument('--samples', type=int, default=10)
    p.add_argument('--width', type=int, default=896)
    p.add_argument('--views', nargs='+', choices=(*VIEWS, 'plate'), default=tuple(VIEWS))
    p.add_argument('--stages', nargs='+', choices=STAGES, default=STAGES)
    args = p.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.mode == 'render' and (not args.sign or args.sign.suffix != '.p35'):
        p.error('Для render нужен --sign taxi.p35')
    (render if args.mode == 'render' else sheet)(args)
