"""Render a matched pair per vehicle, with a ground plane at Z=0 in both views."""
import csv
from pathlib import Path
import os
import subprocess
import sys

import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from GradeView import MODELS, STATES
from LandingView import save_pair_member

TICK = 20


def export(cuts, wheels, before_material, base, new, out):
    from contextlib import ExitStack
    from LandingTrace import read, SOURCE
    from TyreDispatch import compile_contact, dispatch
    with ExitStack() as stack:
        frames = [read(p/'guard.csv') for p in (base, new)]
        for name, mat, rows in zip(STATES, (before_material, SOURCE), frames):
            shader = dispatch(stack, compile_contact(os.environ.get('DXC', 'dxc'), mat), 65536)
            for model, (label, _) in MODELS.items():
                key = model, -1, 0, 0., 0., TICK
                r = rows[key]
                if r['weight'] or r['support'] >= 0. or any(r[k] != v for k, v in frames[0][key].items()):
                    raise ValueError('Unmatched free wheel')
                save_pair_member(cuts, wheels, out, model, label, r, shader, name, TICK)


def render(out):
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 48
    scene.cycles.seed = 57
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = False
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = 912, 764
    scene.view_settings.view_transform = 'AgX'
    scene.world = bpy.data.worlds.new('Soft ambient')
    scene.world.color = (.17, .19, .23)
    camera = bpy.data.cameras.new('Side')
    camera.type = 'ORTHO'
    eye = bpy.data.objects.new('Side', camera)
    scene.collection.objects.link(eye)
    scene.camera = eye

    def material(label, rgb, rough, metal):
        mat = bpy.data.materials.new(label)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get('Principled BSDF')
        bsdf.inputs['Base Color'].default_value = (*rgb, 1.)
        bsdf.inputs['Metallic'].default_value = metal
        bsdf.inputs['Roughness'].default_value = rough
        return mat

    rubber = material('Inspection rubber', (.019, .023, .029), .64, 0.)
    steel = material('Inspection steel', (.31, .33, .35), .37, .72)
    bpy.ops.mesh.primitive_plane_add(size=70)
    bpy.context.object.data.materials.append(material('Ground', (.066, .087, .115), .84, 0.))
    for position, watts, size in [((.72, -.8, 1.55), 61., .85), ((-.7, -.9, .45), 19., .56),
                                  ((-.45, .48, 1.1), 97., .54), ((.84, .18, .46), 19., .36)]:
        data = bpy.data.lights.new('Softbox', 'AREA')
        data.energy, data.size = watts, size
        lamp = bpy.data.objects.new('Softbox', data)
        scene.collection.objects.link(lamp)
        lamp.location = position
        lamp.rotation_euler = (Vector((0., 0., .32))-lamp.location).to_track_quat('-Z', 'Y').to_euler()
    for m in MODELS:
        camera.ortho_scale = .865 if m == 3 else 1.035
        centre = Vector((0., 0., .342 if m == 3 else .407))
        eye.location = centre+Vector((.62, -2., .19))
        eye.rotation_euler = (centre-eye.location).to_track_quat('-Z', 'Y').to_euler()
        for name in STATES:
            stem = f'{m}_{TICK}_{name}'
            with np.load(out/(stem+'.npz')) as data:
                mesh = bpy.data.meshes.new('P35M')
                # Left wheel viewed from -Y. Reflect X to convert the UE frame
                # to Blender's handedness. P35M winding now faces outward.
                xyz = data['xyz']*[-.001, .001, .001]
                mesh.from_pydata(xyz.tolist(), [], data['faces'].tolist())
                mesh.update()
                mesh.materials.append(rubber)
                mesh.materials.append(steel)
                mesh.polygons.foreach_set('material_index', data['labels'].astype('i'))
            obj = bpy.data.objects.new('P35M', mesh)
            scene.collection.objects.link(obj)
            scene.render.filepath = str(out/(stem+'.png'))
            bpy.ops.render.render(write_still=True)
            bpy.data.objects.remove(obj, do_unlink=True)
            bpy.data.meshes.remove(mesh)


def board(out, new):
    from PIL import Image, ImageDraw, ImageFont
    with (new/'ReboundMesh.csv').open() as file:
        selected = [r for r in csv.DictReader(file)
                    if float(r['side']) == -1 and float(r['wet']) == float(r['grade']) == 0.]
    paper = Image.new('RGB', (1888, 2070), '#0d141d')
    draw = ImageDraw.Draw(paper)

    def label(x, y, text, size, colour='#eef3f9', bold=False, align='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), text, font=font, fill=colour, anchor=align)

    tones = ('#ffc78e', '#7de6cc')
    label(24, 46, 'Разрыв боковины  /  Отрыв от дороги', 46, bold=True)
    label(1864, 46, 'Blender Cycles   ·   вне UE', 32, tones[1], True, 'rm')
    label(24, 104, 'Левое переднее колесо     /     Сухая плоскость     /     Подъём кузова на 26 см     /     Шаг 20 при 120 Гц', 26, '#b9cbdc')
    for j, (m, (_, title)) in enumerate(MODELS.items()):
        y = 175+j*925
        row, = [r for r in selected if int(float(r['id'])) == m and int(float(r['tick'])) == TICK]
        for i, key in enumerate(STATES):
            x = 24+928*i
            label(x, y, title+'    /    '+('ДО', 'ПОСЛЕ')[i], 32, tones[i], True)
            with Image.open(out/f'{m}_{TICK}_{key}.png') as frame:
                paper.paste(frame, (x, y+36))
            low, span = (float(row[key+'_'+f]) for f in ('low_mm', 'flat_mm'))
            label(x, y+841, f'До дороги {low:.1f} мм     /     Ширина нижней зоны {span:.1f} мм'.replace('.', ','), 25)
    label(24, 2025, 'Геометрия P35M и поза C++    /    Деформация TYRE_CONTACT через Vulkan    /    Студийные материалы и свет    /    Парные камеры', 23, '#aabdd0')
    paper.save(out/'Rebound.jpg', quality=94, subsampling=0)


if __name__ == '__main__':
    if '--' in sys.argv:
        render(Path(sys.argv[-1]))
    else:
        cuts, wheels, base, new, out = map(Path, sys.argv[1:])
        out.mkdir(parents=True, exist_ok=True)
        export(cuts, wheels, base/'material.py', base, new, out)
        subprocess.run(['blender', '-b', '--factory-startup', '-t', '3', '--python-exit-code', '1',
                        '--python', str(Path(__file__).resolve()), '--', str(out.resolve())], check=True)
        board(out, new)
