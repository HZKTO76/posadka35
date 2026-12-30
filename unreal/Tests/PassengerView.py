"""Passenger placement on the P35M torp 3. From unreal/ after PassengerFrame.
Use bpy 4.3 to render and Pillow with DejaVu Sans for the comparison sheet.
Only the passenger and phone are switched off for each control image.
python Tests/PassengerView.py render OUT --frames POSES --car BAKED/3 --phone phone.p35
python Tests/PassengerView.py render OUT --frames POSES --car BAKED/3 --phone phone.p35 --role hero --phase 1 --views cabin hands
python Tests/PassengerView.py sheet OUT
"""
import argparse
import csv
from math import radians, tan
import json
from pathlib import Path
import sys


VIEWS = {
    # Eye and focus in local UE centimetres, lens on a 36 mm sensor.
    'outside': ((215., 55., 116.), (-12., 5., 102.), 46.),
    'cabin': ((26., -14., 115.), (-14., 35., 108.), 30.),
    'hands': ((34., 30., 110.), (8., 34., 107.5), 21.),
}
WIDTH, HEIGHT = 784, 474
STAGES = ('before', 'after')


def render(args):
    import bpy
    from mathutils import Vector, Matrix
    from DuoPoseView import Source, studio
    from RoofSlideView import Reader, laminate, op, point, setup

    scene = setup(args.samples, 1)
    scene.render.threads = args.threads
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = args.percent
    scene.camera.data.clip_start = .015
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.cycles.max_bounces = 5
    scene.world.color = (.22, .27, .35)
    # Soft fill from the dashboard and side windows, identical for both seats.
    for pos, watts, diameter, tint, side in (
            ((21., 17., 103.), 1.5, .38, (1., .88, .78), 1),
            ((23., -27., 110.), 1.05, .42, (.86, .91, 1.), -1),
            ((5., 126., 119.), 36., .67, (.82, .9, 1.), 1)):
        source = bpy.data.lights.new('Fill', 'AREA')
        source.energy, source.size, source.color = watts, diameter, tint
        studio.aim(op('Fill', source), point(pos), point((-21., 35.*side, 106.)))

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

    def person(name, driver):
        mode = 'drive' if driver else 'seat'
        stream = args.frames/f'{mode}-{name}-{args.phase}.bin'
        data = args.data if name == 'hero' else args.utug or args.data
        # CAR1 draws the glasses and adds a legacy Saray offset. The C++
        # frame already has the Torp seat in it, so cancel the offset.
        with stream.open('rb') as f:
            shift = Vector((.24, -.36, -.245)) if f.read(4) == b'CAR1' else Vector()
        studio.hero_preview.place(Source(data, name), stream, shift, Matrix.Identity(3),
                                  (0., 0., 0., 0.), lambda layer, mesh: op(name+'_'+layer, mesh))

    person('hero' if args.role == 'utug' else 'utug', True)
    baseline = set(scene.objects)
    person(args.role, False)
    with (args.frames/'Frames.csv').open(newline='', encoding='utf8') as f:
        pose, = (row for row in csv.DictReader(f)
                 if row['passenger'] == args.role and int(row['stage']) == args.phase)
    center = tuple(float(pose[axis]) for axis in 'xyz')
    phone = reader.place(str(args.phone.resolve().with_suffix('')), point(center))
    # Conjugate the UE rotator by diag(1,-1,1) to account for Blender Y.
    pitch, yaw, roll = (radians(float(pose[a])) for a in ('pitch', 'yaw', 'roll'))
    phone.rotation_euler = (roll, -pitch, -yaw)
    added = set(scene.objects)-baseline

    for view in args.views:
        if view in ('witness','close'):
            source = (args.frames/(view.title()+'.csv')).read_text().strip().split(',')
            x, y, z, ax, ay, az, field = map(float, source)
            eye, focus, lens = (x, y, z), (ax, ay, az), 18 / tan(radians(field/2))
            scene.render.resolution_x, scene.render.resolution_y = (1148, 480) if view == 'witness' else (980, 514)
        else:
            eye, focus, lens = VIEWS[view]
            scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
        studio.aim(scene.camera, point(eye), point(focus))
        scene.camera.data.lens = lens
        for stage in args.stages:
            for obj in added:
                obj.hide_render = stage == 'before'
            name = f'{args.role}-{args.phase}-{view}-{stage}.png'
            scene.render.filepath = str((args.out/name).resolve())
            bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont

    pad, gap, top, caption = 24, 14, 116, 48
    board = Image.new('RGB', (2*(WIDTH+pad)+gap, top+4*(HEIGHT+caption)+88), '#101923')
    draw = ImageDraw.Draw(board)
    white, soft, green = '#f2f7fa', '#c2d2df', '#8ae6d1'

    def label(x, y, body, size=23, color=white, bold=False, anchor='lm'):
        face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), body, font=ImageFont.truetype(face, size), fill=color, anchor=anchor)

    def frame(col, key):
        x = pad+col*(WIDTH+gap)
        with Image.open(out/(key+'.png')) as im:
            if im.size != (WIDTH, HEIGHT):
                raise ValueError('Expected a full-size still for '+key)
            board.paste(im, (x, y))

    label(pad, 36, 'Два ключа    /    Съёмка у вокзала', 34, bold=True)
    label(board.width-pad, 36, 'Blender Cycles    /    P35H + P35M    /    вне UE', 24, soft, anchor='rm')
    label(pad, 84, 'ДО    /    Место напарника свободно', 25, soft, True)
    label(pad+WIDTH+gap, 84, 'ПОСЛЕ    /    Напарник снимает такси', 25, green, True)
    y = top
    for key, action, take in (
            ('utug-2-outside', 'Вид через лобовое стекло', 'Царёв за рулём    /    Утюг снимает'),
            ('utug-2-cabin', 'В салоне', 'Утюг    /    Телефон поднят'),
            ('hero-1-cabin', 'В салоне после смены ролей', 'Царёв    /    Поднимает телефон')):
        for i, stage in enumerate(STAGES):
            frame(i, key+'-'+stage)
        y += HEIGHT
        label(pad, y+21, action, 22, bold=True)
        label(board.width-pad, y+21, take, 22, soft, anchor='rm')
        y += caption
    label(pad, y+21, 'КРУПНЫЙ ПЛАН    /    Обе позы после правки', 23, green, True)
    y += caption
    frame(0, 'hero-1-hands-after')
    frame(1, 'utug-2-hands-after')
    y += HEIGHT
    label(pad, y+21, 'Царёв    /    0,245 с    ·    Подъём на 55 %', 22, bold=True)
    label(pad+WIDTH+gap, y+21, 'Утюг    /    1,000 с    ·    Подъём на 100 %', 22, bold=True)
    label(pad, y+61, 'Проверка геометрии ВАЗ-2114 и поз из C++    /    Одинаковые камеры и студийный свет в каждой паре',
          20, soft)
    board.save(out/'Passenger.jpg', quality=94, subsampling=0)


def close_sheet(out):
    """Stage 5 is the original glance towards the driver. Stage 4 is the insert."""
    from PIL import Image, ImageDraw, ImageFont
    sheet = Image.new('RGB', (2024, 1250), '#101923')
    ink = ImageDraw.Draw(sheet)
    bold = ImageFont.truetype('DejaVuSans-Bold.ttf', 32)
    normal = ImageFont.truetype('DejaVuSans.ttf', 26)
    ink.text((24, 20), 'Два ключа    /    Телефон в руках пассажира', '#f2f7fa', bold)
    ink.text((2000, 26), 'Blender 4.3 Cycles   /   Поза C++ и сетки P35H, P35M    /    вне UE', '#c0cfe0', normal, anchor='ra')
    for x, phase, title in ((24, 5, 'До'), (1020, 4, 'После')):
        for y, role, name in ((112, 'hero', 'Царёв'), (683, 'utug', 'Утюг')):
            ink.text((x, y-39), title+'    /    '+name, '#81e2c8' if phase == 4 else '#c0cfe0', normal)
            with Image.open(out/f'{role}-{phase}-close-after.png') as im:
                if im.size != (980, 514):
                    raise ValueError('Use full resolution')
                sheet.paste(im, (x, y))
    ink.text((24, 1208), 'Площадь    /    0,85 с    /    Обе позы сняты с новой камеры при одинаковом студийном свете', '#c0cfe0', normal)
    sheet.save(out/'Phone.jpg', quality=94, subsampling=0)


def witness_sheet(out):
    from PIL import Image, ImageDraw, ImageFont

    sheet = Image.new('RGB', (1196, 1140), '#101923')
    ink = ImageDraw.Draw(sheet)
    bold = ImageFont.truetype('DejaVuSans-Bold.ttf', 23)
    normal = ImageFont.truetype('DejaVuSans.ttf', 21)
    ink.text((24, 22), 'Два ключа    /    Разговор на площади', '#f2f7fa', bold)
    ink.text((1172, 22), 'Blender Cycles   /   P35H + P35M   /   вне UE', '#c2d2df', normal, anchor='ra')
    for y, stage, label in ((93, 'before', 'ДО    /    Пассажирское место пустует'),
                            (627, 'after', 'ПОСЛЕ    /    Утюг поворачивается к Царёву')):
        with Image.open(out/f'utug-3-witness-{stage}.png') as im:
            if im.size != (1148, 480):
                raise ValueError('Use full resolution')
            sheet.paste(im, (24, y))
        ink.text((24, y-31), label, '#8ae6d1' if stage == 'after' else '#c2d2df', normal)
    sheet.save(out/'Witness.jpg', quality=94, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode', choices=('render', 'sheet', 'witness', 'close'))
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--frames', type=Path, default=Path('Saved/Passenger'))
    cli.add_argument('--car', type=Path, default=Path('Saved/Torp'))
    cli.add_argument('--phone', type=Path, default=Path('Saved/Passenger/phone.p35'))
    cli.add_argument('--role', choices=('hero', 'utug'), default='utug')
    cli.add_argument('--phase', type=int, choices=range(6), default=2)
    cli.add_argument('--views', choices=(*VIEWS, "witness", "close"), nargs='+', default=tuple(VIEWS))
    cli.add_argument('--stages', choices=STAGES, nargs='+', default=STAGES)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--samples', type=int, default=10)
    cli.add_argument('--threads', type=int, default=3)
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    args.out.mkdir(parents=True, exist_ok=True)
    if args.mode == 'render':
        render(args)
    elif args.mode == 'close':
        close_sheet(args.out)
    elif args.mode == 'witness':
        witness_sheet(args.out)
    else:
        sheet(args.out)
