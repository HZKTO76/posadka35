"""Диагностика P35M на одинаковых камерах двух прогонов check_partial_contact.sh.
Из unreal/ — python3 -B Tests/StampSection.py <PR43> <новый каталог> Saved/StampView
Для рендера нужен Blender 4.3 в PATH и Pillow с DejaVu Sans для подписей.
"""
import os
import sys
from pathlib import Path
import numpy as np

# FR ВАЗ-2114, мокрое покрытие, нулевой развал. Центры в масштабированных
# локальных см из PR43. Поле зрения и сечение в миллиметрах.
CASES = {
    10: ((-13.46869614, 9.24200271, -19.85408877), 5.2, -.65),
    17: ((-17.99793524, 9.16539527, 10.36440383), 11.8, 2.45),
}


def export(root, output, name):
    from StampCross import Tyre, poses
    from TyreFootprint import normals
    tyre = Tyre(root, 3, 1)
    rows = poses(root)
    for tick, (center, field, _) in CASES.items():
        row = rows[3, 1, 1, 0, tick]
        p, v = tyre.deform(row)
        x, z = row['nx'], row['nz']
        d = np.hypot(x, z)
        axes = np.array([[-z/d, 0., x/d], [0., -1., 0.], [-x/d, 0., -z/d]])
        w = 10*(v-center)@axes.T
        tri = w[tyre.faces]
        near = ((tri.max(1) > -field).all(1) & (tri.min(1) < field).all(1))
        # Выбираем весь штрих по центру исходной фаски, даже если
        # разбиение у прорези изменило номера исходных треугольников.
        marks = [[-13.72, 8.747, -20.347]] if tick == 10 else [
            [-18.273, 8.639, 10.908], [-18.584, 8.639, 10.371]]
        means = tyre.points[tyre.faces].mean(1)
        loc = np.flatnonzero(tyre.prints)
        stroke = np.zeros(len(near), bool)
        for pt in marks:
            j = loc[np.argmin(np.linalg.norm(means[loc]-pt, axis=1))]
            stroke |= tyre.labels == tyre.labels[j]
        if stroke.sum() != 6*len(marks):
            raise ValueError("unexpected stroke topology")
        ids = np.flatnonzero(near & (tyre.base | stroke))
        a, b = normals(p, tyre.faces), normals(v, tyre.faces)
        unit = lambda n: n/np.maximum(np.linalg.norm(n, axis=1)[:, None], 1.e-14)
        rot = np.degrees(np.arccos(np.clip((unit(a)*unit(b)).sum(1), -1., 1.)))
        rot[~tyre.valid] = 0.
        colors = np.where(tyre.base, 0, np.where(rot > 90., 2, 1))
        np.savez(output/f'{tick}-{name}.npz', tri=tri[ids], labels=colors[ids],
                 angles=rot[ids], faces=ids, air=row['air'], turns=(rot > 90.).sum())


def blender(output):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new('Inspection')
    scene.world.color = (.017, .032, .050)
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 9
    scene.cycles.use_denoising = False
    scene.render.resolution_x = 900
    scene.render.resolution_y = 390
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = 'Standard'
    camera = bpy.data.cameras.new('Inspection')
    camera.clip_start = .00001
    camera.type = 'ORTHO'
    eye = bpy.data.objects.new('Camera', camera)
    scene.collection.objects.link(eye)
    scene.camera = eye
    eye.location = (0., -.012, .040)
    eye.rotation_euler = (-eye.location).to_track_quat('-Z', 'Y').to_euler()
    palette = [(.045, .073, .107), (.075, .40, .44), (1., .105, .025)]
    mats = []
    for index, color in enumerate(palette):
        mat = bpy.data.materials.new('Diagnostic')
        mat.use_nodes = True
        mats.append(mat)
        graph = mat.node_tree
        new, link = graph.nodes.new, graph.links.new
        ge = new('ShaderNodeNewGeometry')
        dot = new('ShaderNodeVectorMath')
        dot.operation = 'DOT_PRODUCT'
        dot.inputs[1].default_value = (.25, -.88, .40)
        link(ge.outputs['Normal'], dot.inputs[0])
        strength = new('ShaderNodeMath')
        strength.operation = 'MULTIPLY_ADD'
        strength.inputs[1].default_value = .53 if index != 2 else 0.
        strength.inputs[2].default_value = .62 if index != 2 else 1.
        link(dot.outputs['Value'], strength.inputs[0])
        flat = new('ShaderNodeEmission')
        flat.inputs[0].default_value = (*color, 1.)
        link(strength.outputs[0], flat.inputs[1])
        wire = new('ShaderNodeWireframe')
        wire.use_pixel_size = True
        wire.inputs[0].default_value = .95 if index == 0 else 1.6
        ink = new('ShaderNodeEmission')
        ink.inputs[0].default_value = (.12, .19, .24, 1.) if index == 0 else (.65, .90, .90, 1.)
        mix = new('ShaderNodeMixShader')
        link(wire.outputs[0], mix.inputs[0])
        link(flat.outputs[0], mix.inputs[1])
        link(ink.outputs[0], mix.inputs[2])
        link(mix.outputs[0], graph.nodes.get('Material Output').inputs['Surface'])
    for name in ['before', 'after']:
        for tick, (_, field, _) in CASES.items():
            file = output/f'{tick}-{name}'
            data = np.load(file.with_suffix('.npz'))
            mesh = bpy.data.meshes.new('P35M')
            visible = data['labels'] != 0
            xyz = data['tri'][visible].reshape(-1, 3)*.001
            mesh.from_pydata(xyz.tolist(), [], np.arange(len(xyz)).reshape(-1, 3).tolist())
            mesh.update()
            obj = bpy.data.objects.new('Tyre', mesh)
            scene.collection.objects.link(obj)
            for mat in mats:
                mesh.materials.append(mat)
            mesh.polygons.foreach_set('material_index', data['labels'][visible].astype('i'))
            camera.ortho_scale = field*.001
            scene.render.filepath = str(file.with_suffix('.png'))
            bpy.ops.render.render(write_still=True)
            bpy.data.objects.remove(obj, do_unlink=True)


def section(output, tick):
    from PIL import Image, ImageDraw, ImageFont
    dark, light, gray = '#101925', '#edf5fb', '#b9c9de'
    gold, red, teal = '#ffce6a', '#ff6844', '#5be0df'
    board = Image.new('RGB', (1876, 1136), dark)
    draw = ImageDraw.Draw(board)

    def text(x, y, line, size=24, color=light, bold=False, align='lm'):
        family = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), line, font=ImageFont.truetype(family, size), fill=color, anchor=align)

    title = 'Риска пресс-формы' if tick == 10 else 'Стрелка на боковине'
    text(28, 48, 'ВАЗ-2114   /   '+title, 38, light, True)
    text(1848, 48, 'Blender 4.3 Cycles   •   диагностика вне UE', 24, teal, True, 'rm')
    _, field, cut = CASES[tick]
    for x0, name, tag in [(28, 'before', 'ДО'), (948, 'after', 'ПОСЛЕ')]:
        file = output/f'{tick}-{name}'
        data = np.load(file.with_suffix('.npz'))
        if name == 'before':
            air = f"{100*data['air']:.2f}".replace('.', ',')
            text(28, 100, f'Переднее правое колесо   •   Мокрое покрытие   •   Шаг {tick} при 120 Гц   •   Остаток давления {air}%   •   Разрыв 0,612', 25, gray)
        text(x0, 157, tag, 28, teal, True)
        rot = data['angles'][data['labels'] != 0].max()
        text(x0+900, 157, f'Максимальный поворот на оттиске   {rot:.1f}°'.replace('.', ','), 25, light, False, 'rm')
        board.paste(Image.open(file.with_suffix('.png')), (x0, 192))
        x = round(x0+450+cut*900/field)
        for y in range(236, 570, 15):
            draw.line((x, y, x, y+7), gold, width=2)
        text(x, 216, 'A', 20, gold, True, 'mm')
        text(x0+18, 552, 'Оттиск без основы', 20, gray)
        draw.line((x0+805-900/field, 551, x0+805, 551), light, width=4)
        text(x0+821, 551, '1 мм', 21)
        # Пересечение каждого фактического треугольника плоскостью x=cut.
        # На обеих осях один масштаб. Горизонталь радиальная, вертикаль осевая.
        plot = Image.new('RGB', (1800, 760), '#192536')
        lines = ImageDraw.Draw(plot)
        scale = 660 if tick == 10 else 500
        for j in range(-12, 13):
            a, b = 900+scale*.25*j, 380+scale*.25*j
            lines.line((a, 0, a, 760), '#25354a', width=2)
            lines.line((0, b, 1800, b), '#25354a', width=2)
        for label in range(3):
            for triangle in data['tri'][data['labels'] == label]:
                segment = []
                for a, b in zip(triangle, np.roll(triangle, 1, axis=0)):
                    if (a[0] < cut) != (b[0] < cut):
                        _, y, z = a+(b-a)*(cut-a[0])/(b[0]-a[0])
                        segment.append((900+scale*(z+.10), 380+scale*(y+(.15 if tick == 10 else -.16))))
                if len(segment) == 2:
                    lines.line(segment, (gray, teal, red)[label], width=(7, 10, 13)[label])
                    if label:
                        for a, b in segment:
                            lines.ellipse((a-8, b-8, a+8, b+8), fill=light)
        board.paste(plot.resize((900, 380), Image.Resampling.LANCZOS), (x0, 594))
        text(x0+18, 625, 'Сечение A', 22, gold, True)
        text(x0+18, 943, 'Шаг сетки 0,25 мм', 20, gray)
    text(28, 1017, 'Основа боковины', 24, gray, True)
    text(350, 1017, 'Оттиск', 24, teal, True)
    text(517, 1017, 'Поворот нормали > 90°', 24, red, True)
    text(1848, 1017, 'Белые точки отмечают пересечения с рёбрами.', 22, gray, False, 'rm')
    text(28, 1060, 'Отсчёт от исходной сетки до смещения вершин. Часть оттиска входит в резину по конструкции.', 23)
    text(28, 1100, 'Камеры и плоскость сечения одинаковые   /   P35M   /   TyreOnset   /   CPU TYRE_CONTACT   /   Сечения рассчитаны по треугольникам', 21, gray)
    board.save(output/f'Pair{tick}.jpg', quality=96, subsampling=0)


def main():
    import subprocess
    before, after, output = map(Path, sys.argv[1:])
    output.mkdir(parents=True, exist_ok=True)
    export(before, output, 'before')
    export(after, output, 'after')
    subprocess.run(['blender', '-b', '--factory-startup', '-t', '1', '--python-exit-code', '1',
                    '--python', str(Path(__file__).resolve()), '--', str(output.resolve())], check=True)


    for tick in CASES:
        section(output, tick)


if __name__ == '__main__':
    if '--' in sys.argv:
        blender(Path(sys.argv[-1]))
    else:
        main()
