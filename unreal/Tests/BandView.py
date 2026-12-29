"""Side rail versus 2114 tyre. C++ replay and actual P35M/CPD through DXC and Vulkan.
From unreal/ run export, render (bpy 4.3), then sheet (Pillow). See the handoff.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np

sys.path.insert(0, str(Path('Tests').resolve()))

STATES = ('before', 'after')
END = 24


def trace(out):
    import LandingActor
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp)/'BandView.cpp'
        exe = src.with_suffix('.exe')
        kit = LandingActor.source().split('static void Landing(')[0]
        src.write_text(kit + Path(__file__).with_suffix('.inl').read_text(encoding='utf-8'), encoding='utf-8')
        subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++20', '-O2', '-Wall', '-Wextra', '-Wshadow',
                        '-Werror', '-pedantic', '-ITests', '-ISource/Posadka35', '-ISource/PosadkaBake/Private',
                        str(src), '-o', str(exe)], check=True)
        subprocess.run([exe, *(out/(state+'.csv') for state in STATES)], check=True)


def rows(out, state):
    with (out/(state+'.csv')).open() as stream:
        seq = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    if [r['tick'] for r in seq] != list(range(1, 37)) or any(
            r['tear'] != seq[0]['tear'] or r['site'] != seq[0]['site'] for r in seq):
        raise ValueError('unstable cut or missing tick')
    if state == 'before':
        if any(r['tear'] or r['air'] != 1. for r in seq):
            raise ValueError('baseline already damaged')
    elif (not seq[0]['tear'] or seq[END-1]['air'] != 0. or
          any(r['air'] < s['air'] for r, s in zip(seq, seq[1:]))):
        raise ValueError('unexpected sidewall damage or leakage')
    return seq


def export(out, flex, cutter):
    from LandingTrace import SOURCE, load
    from TyreDispatch import compile_contact, dispatch
    trace(out)
    name = 'stock_samara_tyre_l'
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(os.environ.get('DXC', 'dxc'), SOURCE), 65536)
        for state in STATES:
            seq = rows(out, state)
            r = seq[0]
            folder = flex
            if r['tear']:
                folder = out/'cut'
                subprocess.run([cutter, flex, folder, str(r['site']), str(r['tear']), name, '--heel'], check=True)
            v, f = load(folder, 3, -1)
            tags = np.frombuffer((folder/(name+'.p35')).read_bytes(), np.uint8, len(v)*36, offset=24)[35::36]
            if r['tear'] and not {250, 251}.issubset(tags[f].ravel()):
                raise ValueError('missing bevel or exposed cord')
            for tick in (1, END):
                r = seq[tick-1]
                up = np.array([r[k] for k in ('ux', 'uy', 'uz')])
                ahead = np.array([r[k] for k in ('fx', 'fy', 'fz')])
                rot = np.column_stack((ahead, np.cross(up, ahead), up))
                scale = np.array([r['scale'], r['width'], r['scale']])
                if not np.allclose(rot @ rot.T, np.eye(3), atol=1.e-6):
                    raise ValueError('invalid wheel transform')
                p = v[:, :3]
                if r['tear']:
                    plane = [r[k] for k in ('c20', 'c21', 'c22', 'c23')]
                    if not r['weight'] or not np.allclose(plane, [*(scale*up), r['height']], atol=1.e-5):
                        raise ValueError('mismatched road contact')
                    # LandingActor.WheelPose rejects rim dents, arch pressure and a second tear.
                    cpd = [r['drop'], r['tear'], r['site'], -1., r['flange'], r['shift'], r['angle'],
                           r['arc'], *([0.]*12), *plane, r['weight'], 0., 1., r['rebound']]
                    p = shader(v, cpd, up)
                xyz = (p*scale) @ rot + [0., 0., r['height']]
                floor = xyz[f, 2].min()*10.
                print(state, 'tick', tick, 'pressure', r['air'], 'hub cm', r['height'],
                      'lowest tyre vertex mm', floor, flush=True)
                # The moulded tread extends 4 mm below the nominal 280.8 mm radius.
                if not np.isfinite(xyz).all() or not -5. <= floor <= 1.:
                    raise ValueError('invalid tyre support')
                prefix = 'macro_' if tick == 1 else ''
                np.savez_compressed(out/(prefix+state+'.npz'), xyz=xyz, faces=f, tags=tags,
                                    basis=rot, scale=scale, height=r['height'])


def macro(out):
    import bpy
    from mathutils import Vector
    from ArchView import finish, build
    cut = np.load(out/'macro_after.npz')
    cord = cut['xyz'][cut['tags'] == 250]
    focus = Vector(np.median(cord, axis=0)*[.01, -.01, .01])
    for state in STATES:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = 'CYCLES'
        scene.render.threads_mode = 'FIXED'
        scene.render.threads = 2
        scene.cycles.samples = 16
        scene.cycles.seed = 35
        scene.cycles.use_denoising = True
        scene.cycles.max_bounces = 4
        scene.render.resolution_percentage = 100
        scene.render.resolution_x, scene.render.resolution_y = 800, 380
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Medium High Contrast'
        scene.world = bpy.data.worlds.new('Studio')
        scene.world.color = (.13, .15, .18)
        data = np.load(out/('macro_'+state+'.npz'))
        tyre = finish('Rubber', (.021, .022, .024), .57, 0., 1200.)
        lip = finish('Torn edge', (.042, .041, .039), .8)
        cord_mat = finish('Threads', (.27, .21, .16), .69)
        tag = data['tags'][data['faces']].min(axis=1)
        ids = (tag == 251).astype(int)+2*(tag == 250)
        build('2114', data['xyz'], data['faces'], [tyre, lip, cord_mat], ids)
        camera = bpy.data.cameras.new('Outer sidewall')
        eye = bpy.data.objects.new('Outer sidewall', camera)
        scene.collection.objects.link(eye)
        scene.camera = eye
        camera.type, camera.ortho_scale = 'ORTHO', .141
        camera.clip_start = .001
        eye.location = focus + Vector((-.043, .24, .026))
        eye.rotation_euler = (focus-eye.location).to_track_quat('-Z', 'Y').to_euler()
        for xyz, power, span, color in (((-.23, .06, .17), 6., .13, (.7, .82, 1.)),
                                        ((.18, .09, .16), 5., .12, (1., .85, .65)),
                                        ((-.07, .27, -.12), 4., .13, (.90, .94, 1.))):
            block = bpy.data.lights.new('Softbox', 'AREA')
            block.energy, block.size, block.color = .16*power, span, color
            lamp = bpy.data.objects.new('Softbox', block)
            scene.collection.objects.link(lamp)
            lamp.location = focus+Vector(xyz)
            lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str((out/('macro_'+state+'.png')).resolve())
        bpy.ops.render.render(write_still=True)


def render(out, wheels, brakes):
    import bpy
    from LandingWheelView import render as whole
    print('Blender', bpy.app.version_string, 'Cycles outside UE')
    whole(out, wheels, brakes)
    macro(out)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    bg, ink, dim, mint, amber = '#101920', '#f0f5f6', '#abc1cb', '#7ee5c3', '#ffbc78'
    plate = Image.new('RGB', (1664, 1550), bg)
    draw = ImageDraw.Draw(plate)

    def label(x, y, text, size=22, color=ink, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), text, fill=color, font=font, anchor=anchor)

    label(24, 43, 'ВАЗ-2114    /    Удар кромкой по боковине', 41, bold=True)
    label(1640, 44, 'R13     /     ПЕРЕДНЕЕ ЛЕВОЕ', 24, dim, True, 'rm')
    label(24, 104, '12 м/с    ·    Высота кромки 180 мм    ·    Центр над осью R + 20 мм    ·    Расчётное перекрытие 70 мм', 26, dim)
    draw.line((24, 145, 1640, 145), '#40505d', 2)
    label(24, 185, 'До   /   Удар пропущен', 30, amber, True)
    label(840, 185, 'После   /   Разрыв корда', 30, mint, True)
    for i, state in enumerate(STATES):
        x = 24+816*i
        seq = rows(out, state)
        with Image.open(out/('macro_'+state+'.png')) as src:
            plate.paste(src.convert('RGB'), (x, 219))
        with Image.open(out/(state+'.png')) as src:
            plate.paste(src.convert('RGB'), (x, 680))
        air = f"{100.*seq[0]['air']:.2f}".replace('.', ',')
        label(x, 637, '8,33 мс     /     Давление '+air+' %', 24)
        late = seq[END-1]
        centre = f"{10.*late['height']:.1f}".replace('.', ',')
        label(x, 1420, f"200 мс     /     Давление {late['air']*100.:.0f} %     /     Ступица {centre} мм", 24)
    draw.line((24, 1460, 1640, 1460), '#40505d', 2)
    label(24, 1505, 'Blender 4.3 Cycles    /    Вне UE', 25, mint, True)
    label(1640, 1505, 'Сетка P35M    ·    C++ и TYRE_CONTACT    ·    Одна камера и свет в каждой паре', 23, dim, anchor='rm')
    plate.save(out/'SideBand.jpg', quality=94, subsampling=0)
    plate.resize((998, 930), Image.Resampling.LANCZOS).save(out/'preview.jpg', quality=93)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest='mode', required=True)
    for mode, args in [('export', ['out', 'flex', 'cutter']), ('render', ['out', 'wheels', 'brakes']),
                       ('sheet', ['out'])]:
        cli = modes.add_parser(mode)
        for key in args:
            cli.add_argument(key, type=Path)
    values = vars(parser.parse_args())
    {'export': export, 'render': render, 'sheet': sheet}[values.pop('mode')](**values)
