"""Right R13 sidewall at zero radians. Raw cut P35M meshes, no contact offset.
  python3 -B Tests/R13ReliefView.py prepare OLD_CUTS NEW_CUTS GUARD.csv OUT
  python3 -B Tests/R13ReliefView.py render OUT    (bpy 4.3)
  python3 -B Tests/R13ReliefView.py sheet OUT     (Pillow)
"""
import argparse
from pathlib import Path

import numpy as np


STATES = ('before', 'after')
WIDTH, HEIGHT = 720, 390
FOCUS = np.array([24.70, 8.86, .42])  # unscaled local cm


def prepare(before, after, guard, out):
    from LandingTrace import dims, load, read
    from StampCross import Tyre
    scale, = {tuple(dims(r)) for key, r in read(guard).items() if key[:2] == (3, 1)}
    out.mkdir(exist_ok=True, parents=True)
    for state, folder in zip(STATES, (before, after)):
        v, faces = load(folder, 3, 1)
        tyre = Tyre(folder, 3, 1)
        if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
            raise ValueError('P35M indexing mismatch')
        data = (folder/'stock_samara_tyre_r.p35').read_bytes()
        alpha = np.frombuffer(data, np.uint8, len(v)*36, offset=24)[35::36]
        tag = alpha[faces].min(1)
        ids = (tag == 251).astype(int)+2*(tag == 250)+3*tyre.prints
        np.savez(out/f'relief_{state}.npz', xyz=v[:, :3]*scale, faces=faces,
                 ids=ids, shell=tyre.base, focus=FOCUS*scale)


def render(out):
    import bpy
    from mathutils import Vector
    from ArchView import build, finish
    print('Blender', bpy.app.version_string)
    for state in STATES:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = 'CYCLES'
        scene.render.threads_mode = 'FIXED'
        scene.render.threads = 2
        scene.cycles.samples = 24
        scene.cycles.max_bounces = 3
        scene.cycles.seed = 35
        scene.cycles.use_denoising = True
        scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
        scene.render.resolution_percentage = 100
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Medium High Contrast'
        scene.world = bpy.data.worlds.new('Studio')
        scene.world.color = (.043, .055, .072)

        rubber = finish('Rubber', (.016, .017, .019), .715, 0., 3000.)
        lip = finish('Torn edge', (.039, .036, .032), .78, 0., 3800.)
        cord = finish('Fibre', (.36, .265, .164), .73)
        ridge = finish('Mould mark', (.026, .196, .173), .54, 0., 3000.)
        for mat in (rubber, lip, ridge):
            bump = next(n for n in mat.node_tree.nodes if n.type == 'BUMP')
            bump.inputs['Distance'].default_value = .00015
            bsdf = mat.node_tree.nodes.get('Principled BSDF')
            bsdf.inputs['Specular IOR Level'].default_value = .135
        nodes = rubber.node_tree.nodes
        link = rubber.node_tree.links.new
        grain = next(n for n in nodes if n.type == 'TEX_NOISE')
        dust = nodes.new('ShaderNodeValToRGB')
        dust.color_ramp.elements[0].position = .38
        dust.color_ramp.elements[0].color = (.012, .014, .017, 1.)
        dust.color_ramp.elements[1].position = .81
        dust.color_ramp.elements[1].color = (.046, .040, .034, 1.)
        link(grain.outputs['Fac'], dust.inputs['Fac'])
        link(dust.outputs['Color'], nodes.get('Principled BSDF').inputs['Base Color'])
        with np.load(out/f'relief_{state}.npz') as data:
            build('R13', data['xyz'], data['faces'], [rubber, lip, cord, ridge], data['ids'])
            focus = Vector(data['focus']*[.01, -.01, .01])
        cam = bpy.data.cameras.new('Macro')
        eye = bpy.data.objects.new('Macro', cam)
        scene.collection.objects.link(eye)
        scene.camera = eye
        cam.type, cam.ortho_scale, cam.clip_start = 'ORTHO', .030, .001
        eye.location = focus+Vector((.067, -.115, .202))
        eye.rotation_euler = (focus-eye.location).to_track_quat('-Z', 'Y').to_euler()
        for pos, watts, span, rgb in (((-.22, -.048, .135), 5., .082, (.77, .88, 1.)),
                                      ((.14, -.28, .16), 4., .16, (1., .89, .72)),
                                      ((.03, -.084, -.18), 2.5, .10, (.84, .903, 1.))):
            light = bpy.data.lights.new('Softbox', 'AREA')
            light.energy, light.size, light.color = .31*watts, span, rgb
            lamp = bpy.data.objects.new('Softbox', light)
            scene.collection.objects.link(lamp)
            lamp.location = focus+Vector(pos)
            lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str((out/f'relief_{state}.png').resolve())
        bpy.ops.render.render(write_still=True)


def section(data):
    """Intersect actual triangles, then measure along Y at the outer foot."""
    x = data['focus'][0]*10.
    points = data['xyz']*10.

    def profile(mask):
        tris = points[data['faces'][mask]]
        tris = tris[(tris[:, :, 0].min(1) < x) & (tris[:, :, 0].max(1) >= x)]
        edges = tris[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2, 3)
        cuts = edges[(edges[:, :, 0].min(1) < x) & (edges[:, :, 0].max(1) >= x)]
        a, b = cuts.transpose(1, 0, 2)
        t = (x-a[:, 0])/(b[:, 0]-a[:, 0])
        zy = (a+t[:, None]*(b-a))[:, [2, 1]].reshape(len(tris), 2, 2)
        return zy[(zy[:, :, 0].min(1) < 5.85) & (zy[:, :, 0].max(1) > 2.9)
                  & (zy[:, :, 1].max(1) > 81.)]

    shell = profile(data['shell'] | (data['ids'] == 1))
    ridge = profile(data['ids'] == 3)
    z, y = max(map(tuple, ridge.reshape(-1, 2)))
    (a, b), = shell[(shell[:, :, 0].min(1) <= z) & (shell[:, :, 0].max(1) > z)]
    base = a[1]+(z-a[0])*(b[1]-a[1])/(b[0]-a[0])
    print('X, Z, edge Y, shell Y, delta Y (mm)', x, z, y, base, y-base)
    return shell, ridge, z, y, base


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    bg, ink, dim = '#101921', '#f1f5f8', '#b5c7d3'
    base, teal, amber, mint = '#c8d9e7', '#53dbce', '#ffbb78', '#92e6b5'
    size = 1500, 1112
    plate = Image.new('RGB', (size[0]*2, size[1]*2), bg)
    draw = ImageDraw.Draw(plate)

    def text(x, y, string, px, color=ink, bold=False, anchor='lm'):
        name = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        font = ImageFont.truetype(name, 2*px)
        draw.text((2*x, 2*y), string, font=font, anchor=anchor, fill=color)

    def line(x, y, u, v, color, width=1):
        draw.line((x*2, y*2, u*2, v*2), fill=color, width=width*2)

    text(20, 37, 'Посадка риски у разрыва боковины', 33, bold=True)
    text(1480, 38, 'ВАЗ-2114    /    R13    /    Правая шина', 24, dim, anchor='rm')
    text(20, 550, 'Сечение при X = 247 мм', 24, bold=True)
    for x, color, label in [(600, base, 'Основа'), (795, teal, 'Риска')]:
        line(x, 550, x+39, 550, color, 5)
        text(x+54, 550, label, 21)
    text(1480, 550, 'Шаг сетки 0,5 мм по обеим осям', 21, dim, anchor='rm')
    text(20, 1078, 'Blender 4.3 Cycles    /    Вне UE    /    P35M без нагрузки и WPO    /    Разрыв при 0 рад', 20, dim)
    text(1480, 1078, 'Ширина кадра 30 мм', 20, dim, anchor='rm')

    for i, state in enumerate(STATES):
        with np.load(out/f'relief_{state}.npz') as data:
            shell, ridge, z, y, support = section(data)
        if (y > support) != (i == 0) or y == support:
            raise ValueError('unexpected foot clearance')
        left = 20+i*(WIDTH+20)
        color = mint if i else amber
        text(left, 87, 'После правки' if i else 'До правки', 23, color, True)

        def screen(u, v):
            return left+80+(u-3.)*224, 978-(v-81.)*224

        with Image.open(out/f'relief_{state}.png') as img:
            if img.size != (WIDTH, HEIGHT):
                raise ValueError(img.size)
            plate.paste(img.resize((WIDTH*2, HEIGHT*2), Image.Resampling.LANCZOS), (left*2, 230))
        # The same camera target lies in the section plane in both shots.
        cx, cy = left+WIDTH//2, 115+HEIGHT//2
        box = (2*cx-65, 2*cy-65, 2*cx+65, 2*cy+65)
        for start in range(0, 360, 90):
            draw.arc(box, start+11, start+79, fill=bg, width=6)
            draw.arc(box, start+11, start+79, fill=color, width=4)

        # The local shell is a single-valued function Y(Z) in this crop.
        x0, y0 = screen(2.9, 82.75)
        x1, y1 = screen(5.85, 81.)
        # Clip only the drawing. Keep the measured segments at full precision.
        for segment in shell:
            for axis, limit, direction in [(0, 5.85, 1), (1, 81., -1)]:
                outside = (segment[:, axis]-limit)*direction > 0
                if outside.any():
                    a, b = segment
                    segment[outside] = a+(b-a)*((limit-a[axis])/(b[axis]-a[axis]))
        draw.rectangle((2*x0, 2*y0, 2*x1, 2*y1), '#14232f')
        for a, b in shell:
            ax, ay = screen(*a)
            bx, by = screen(*b)
            draw.polygon([(2*ax, 2*ay), (2*bx, 2*by), (2*bx, 2*y1), (2*ax, 2*y1)], '#344959')
        for u in np.arange(3., 5.75, .5):
            xx, _ = screen(u, 81.)
            line(xx, y0, xx, y1, '#496070')
            text(xx, y1+24, f'{u:.1f}'.replace('.', ','), 18, dim, anchor='mm')
        for v in np.arange(81., 82.75, .5):
            _, yy = screen(3., v)
            line(x0, yy, x1, yy, '#496070')
            text(x0-8, yy, f'{v:.1f}'.replace('.', ','), 18, dim, anchor='rm')
        text(x0-8, y0+5, 'Y, мм', 17, dim, anchor='rm')
        text(x1, y1+24, 'Z, мм', 17, dim, anchor='rm')
        for segments, pen, width in [(shell, base, 3), (ridge, teal, 5)]:
            for a, b in segments:
                line(*screen(*a), *screen(*b), pen, width)

        xx, yy = screen(z, y)
        _, sy = screen(z, support)
        # Guides distinguish the measured separation from a profile edge.
        for row in (yy, sy):
            line(xx+8, row, xx+66, row, color, 1)
        line(xx+56, yy, xx+56, sy, color, 2)
        for row in (yy, sy):
            line(xx+50, row+6, xx+62, row-6, color, 2)
        draw.ellipse((2*xx-12, 2*yy-12, 2*xx+12, 2*yy+12), fill=color, outline=bg, width=3)
        text(xx+80, (yy+sy)/2, f'{abs(y-support):.3f} мм'.replace('.', ','), 24, color, True)
        text(left+WIDTH, 87, 'Край утоплен' if i else 'Зазор под краем', 22, dim, anchor='rm')

    plate = plate.resize(size, Image.Resampling.LANCZOS)
    plate.save(out/'Relief.jpg', quality=91, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest='action', required=True)
    prep = sub.add_parser('prepare')
    for name in ('before', 'after', 'guard', 'out'):
        prep.add_argument(name, type=Path)
    for mode in ('render', 'sheet'):
        sub.add_parser(mode).add_argument('out', type=Path)
    args = vars(cli.parse_args())
    globals()[args.pop('action')](**args)
