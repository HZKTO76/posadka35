"""ВАЗ-2114 и Нива MT на шаге 3. Геометрия P35M, CPU TYRE_CONTACT, Blender 4.3.
Из unreal/ после check_partial_contact.sh:
python3 -B Tests/GradeView.py <Partial> <каталог stock_*_rim2_l.p35> <вывод>
Вторая папка содержит штатные ободы samara и niva. Нужен Pillow с DejaVu Sans.
Поворот колеса вместе с дорогой изолирует интерполяцию оси в WPO.
"""
from pathlib import Path
import sys
import numpy as np

MODELS = {3: ('samara', 'ВАЗ-2114'), 17: ('niva', 'Нива MT')}
STATES = ('before', 'after')


def rim(path):
    import struct
    raw = path.read_bytes()
    sig, version, parts = struct.unpack_from('<4sII', raw)
    if (sig, version) != (b'P35M', 1):
        raise ValueError(path)
    start = 12
    for _ in range(parts):
        _, nv, ni = struct.unpack_from('<III', raw, start)
        start += 12
        points = np.frombuffer(raw, '<f4', nv*9, start).reshape(-1, 9)[:, :3].astype(float)
        start += 36*nv
        triangles = np.frombuffer(raw, '<u4', ni, start).reshape(-1, 3)
        start += 4*ni
        yield points, triangles


def unit(v):
    return v/np.linalg.norm(v)


def transform(points, row):
    n = np.array([row['nx'], row['axis'], row['nz']])
    x = unit(np.array([n[2], 0., -n[0]]))
    y = np.cross(n, x)
    scaled = points*[row['scale'], row['width'], row['scale']]
    return 10.*(scaled@np.column_stack((x, y, n))+[0., 0., row['height']])


def export(folder, wheels, out):
    import csv
    from TornContact import PROFILES, mesh, offset, seated, smooth, tread_mask
    with (folder/'poses.csv').open() as source:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(source)]
    for m, (profile, _) in MODELS.items():
        vertices, triangles = mesh(folder/f'stock_{PROFILES[m]}_tyre_l.p35')
        p, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
        ids = ids.reshape(-1)
        faces = ids[triangles]
        used = np.unique(faces)
        lugs = tread_mask(vertices, triangles, ids) if m == 17 else None
        for grade in (-10, 10):
            # Максимум по исходному прогону PartialGrade на шаге 3 для каждого знака.
            r, = [row for row in rows if row['id'] == m and row['side'] == -1
                  and row['wet'] == int(grade > 0) and row['tick'] == 3 and row['camber'] == 0]
            n = np.array([r['nx'], r['axis'], r['nz']])
            plane = n*[r['scale'], r['width'], r['scale']]
            along = unit(np.array([n[2], 0., -n[0]]))
            up = unit(n+.01*grade*along)
            vertical, down = -unit(up[[0, 2]]), -unit(plane[[0, 2]])
            weight = r['weight']
            blend_new = weight+(1.-weight)*smooth(0., .25, weight)
            for name, blend in zip(STATES, [weight, blend_new]):
                axis = unit((1.-blend)*vertical+blend*down)
                q = p+offset(p, r['drop'], r['tear'], 0., -1, r['flange'], axis, True,
                             r['shift'], r['angle'], r['arc'],heel=name=="after")
                v = seated(p, q, plane, r['height'], r['drop'], r['flange'], -1,
                           weight, lugs=lugs, first_down=axis, heel=name=="after", tear=r["tear"])
                tyre = transform(v, r)
                idx = used[np.argmin(tyre[used, 2])]
                xyz, f, labels = [tyre], [faces], [np.zeros(len(faces), 'i')]
                size = len(tyre)
                for pts, tri in rim(wheels/f'stock_{profile}_rim2_l.p35'):
                    xyz.append(transform(pts, r))
                    f.append(size+tri)
                    labels.append(np.ones(len(tri), 'i'))
                    size += len(pts)
                print(m, grade, name, tyre[idx], r['air'], weight)
                np.savez_compressed(out/f'{m}_{grade}_{name}.npz', xyz=np.vstack(xyz), faces=np.vstack(f),
                                    labels=np.concatenate(labels), low=tyre[idx], air=r['air'],
                                    height=r['height']*10., weight=weight)


def blender(out, grades=(-10, 10), fixed_camera=False, contact_width=.180):
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.seed = 3
    scene.cycles.use_denoising = False
    scene.cycles.max_bounces = 1
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = 840
    scene.view_settings.view_transform = 'AgX'
    scene.world = bpy.data.worlds.new('Studio')
    scene.world.color = (.023, .040, .064)
    cam = bpy.data.cameras.new('Side')
    cam.type = 'ORTHO'
    cam.clip_start = .00001
    eye = bpy.data.objects.new('Side', cam)
    scene.collection.objects.link(eye)
    scene.camera = eye
    eye.rotation_euler = Vector((0., 1., 0.)).to_track_quat('-Z', 'Y').to_euler()

    def lamp(pos, power, span):
        light = bpy.data.lights.new('Softbox', 'AREA')
        light.energy, light.size = power, span
        obj = bpy.data.objects.new('Softbox', light)
        scene.collection.objects.link(obj)
        obj.location = pos
        obj.rotation_euler = (Vector((0., 0., .2))-obj.location).to_track_quat('-Z', 'Y').to_euler()

    lamp((.5, -.72, .8), 44., .49)
    lamp((-.55, -.3, .33), 16., .42)
    lamp((.33, .15, .6), 26., .65)
    lamp((-.21, -.05, -.3), 11., .28)
    for m in MODELS:
        for grade in grades:
            angle = np.arctan(.01*grade)
            c, s = np.cos(angle), np.sin(angle)
            for name in STATES:
                stem = f'{m}_{grade}_{name}'
                data = np.load(out/(stem+'.npz'))
                x, y, z = data['xyz'].T
                xyz = np.column_stack((x*c-z*s, y, x*s+z*c))*.001
                mesh = bpy.data.meshes.new('P35M')
                mesh.from_pydata(xyz.tolist(), [], data['faces'][:, ::-1].tolist())
                mesh.update()
                obj = bpy.data.objects.new('P35M', mesh)
                scene.collection.objects.link(obj)
                for metal in (False, True):
                    mat = bpy.data.materials.new('Inspection')
                    mat.use_nodes = True
                    g = mat.node_tree
                    new, link = g.nodes.new, g.links.new
                    surface = g.nodes.get('Principled BSDF')
                    color = (.215, .24, .255) if metal else (.034, .044, .055)
                    surface.inputs['Base Color'].default_value = (*color, 1.)
                    surface.inputs['Metallic'].default_value = .63 if metal else .02
                    surface.inputs['Roughness'].default_value = .47 if metal else .62
                    if not metal:
                        pos = new('ShaderNodeNewGeometry')
                        depth = new('ShaderNodeVectorMath')
                        depth.operation = 'DOT_PRODUCT'
                        depth.inputs[1].default_value = (-s, 0., c)
                        link(pos.outputs['Position'], depth.inputs[0])
                        below = new('ShaderNodeMath')
                        below.operation = 'LESS_THAN'
                        below.inputs[1].default_value = 0.
                        link(depth.outputs['Value'], below.inputs[0])
                        ink = new('ShaderNodeEmission')
                        ink.inputs[0].default_value = (1., .12, .012, 1.)
                        ink.inputs[1].default_value = 1.65
                        mix = new('ShaderNodeMixShader')
                        link(below.outputs[0], mix.inputs[0])
                        link(surface.outputs[0], mix.inputs[1])
                        link(ink.outputs[0], mix.inputs[2])
                        link(mix.outputs[0], g.nodes.get('Material Output').inputs['Surface'])
                    mesh.materials.append(mat)
                mesh.polygons.foreach_set('material_index', data['labels'].astype('i'))
                for kind in ('side', 'contact'):
                    wide = kind == 'side'
                    cam.ortho_scale = (1.06 if m == 3 else 1.29) if wide else contact_width
                    scene.render.resolution_y = 510 if wide else 244
                    centre = (300. if m==3 else 360.) if fixed_camera else data['height']
                    eye.location = (0., -2., .001*centre if wide else .006)
                    scene.render.filepath = str(out/(stem+'_'+kind+'.png'))
                    bpy.ops.render.render(write_still=True)
                bpy.data.objects.remove(obj, do_unlink=True)
                bpy.data.meshes.remove(mesh)


def sheet(out, model):
    from PIL import Image, ImageDraw, ImageFont
    dark, light, gray = '#101925', '#edf5fb', '#b9cadc'
    gold, orange, teal = '#ffce6a', '#ff9361', '#5be0df'
    board = Image.new('RGB', (1748, 2062), dark)
    draw = ImageDraw.Draw(board)

    def text(x, y, line, size=24, color=light, bold=False, align='lm'):
        family = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), line, font=ImageFont.truetype(family, size), fill=color, anchor=align)

    text(24, 46, MODELS[model][1]+'   /   Частичный разрыв на уклоне', 38, light, True)
    text(1724, 47, 'Blender 4.3 Cycles   •   вне UE', 24, teal, True, 'rm')
    text(24, 98, 'Переднее левое колесо   •   Шаг 3 при 120 Гц   •   Остаток давления 70,87%   •   Разрыв 0,612   •   Вес прижатия 0,628', 25, gray)
    for y0, grade, tag in ((130, 10, 'Подъём +10%   /   мокро'), (1018, -10, 'Спуск −10%   /   сухо')):
        text(24, y0+27, tag, 28, gold, True)
        for x0, name, label in [(24, 'before', 'ДО'), (884, 'after', 'ПОСЛЕ')]:
            stem = f'{model}_{grade}_{name}'
            data = np.load(out/(stem+'.npz'))
            text(x0, y0+79, label, 26, teal, True)
            mm = f"{-data['low'][2]:.3f}".replace('.', ',')
            text(x0+840, y0+79, 'Под плоскостью   '+mm+' мм', 25, light, True, 'rm')
            for wide, kind in ((True, 'side'), (False, 'contact')):
                frame = Image.open(out/(stem+'_'+kind+'.png')).convert('RGB')
                ink = ImageDraw.Draw(frame)
                w, h = frame.size
                span = (1060. if model == 3 else 1290.) if wide else 180.
                scale = w/span
                center = data['height'] if wide else 6.
                # Дорога проходит через начало координат. Орто-камера
                # смотрит точно вдоль оси Y, виден нижний контур всей шины.
                base = h*.5+scale*center
                line = lambda x: round(base-grade*.01*(x-w*.5))
                ink.line((0, line(0), w, line(w)), fill=gold, width=2)
                if not wide:
                    px, _, depth = data['low']
                    angle = np.arctan(.01*grade)
                    x = w*.5+scale*(px*np.cos(angle)-depth*np.sin(angle))
                    y = base-scale*(px*np.sin(angle)+depth*np.cos(angle))
                    ink.ellipse((x-4, y-4, x+4, y+4), fill=light, outline=dark, width=1)
                    start = 23 if grade < 0 else w-23
                    ink.line((start, h-24, start-np.sign(grade)*scale*10, h-24), light, 4)
                board.paste(frame, (x0, y0+(106 if wide else 626)))
                if not wide:
                    text(x0+(91 if grade < 0 else 684), y0+846, '10 мм', 19, light, True)
    text(24, 1930, 'Плоскость дороги', 23, gold, True)
    text(337, 1930, 'Резина ниже поверхности', 23, orange, True)
    text(835, 1930, 'Белой точкой отмечена самая низкая вершина.', 22)
    text(24, 1980, 'Синтетический тест. Колесо и дорогу поворачиваем вместе. Поза шасси и вес прижатия сохранены.', 24, gray)
    text(24, 2026, 'P35M   /   TyreOnset   /   CPU TYRE_CONTACT   /   Одинаковая камера в каждой паре   /   Глубина измерена по нормали к дороге', 22, gray)
    board.save(out/f'Grade{model}.jpg', quality=96, subsampling=0)


def main():
    import subprocess
    folder, wheels, out = map(Path, sys.argv[1:])
    out.mkdir(parents=True, exist_ok=True)
    export(folder, wheels, out)
    subprocess.run(['blender', '-b', '--factory-startup', '-t', '1', '--python-exit-code', '1',
                    '--python', str(Path(__file__).resolve()), '--', str(out.resolve())], check=True)
    for model in MODELS:
        sheet(out, model)


if __name__ == '__main__':
    if '--' in sys.argv:
        blender(Path(sys.argv[-1]))
    else:
        main()
