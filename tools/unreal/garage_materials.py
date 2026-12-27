"""Приближение WORKSHOP и WINDSCREEN из make_materials.py для Cycles.

Цвет, рельеф и потёртости используют карты Unreal. Производные пикселя
в превью заменены постоянной шириной штриха, микрорельеф — узлами Bump.
"""
import bpy


def decorate(room, folder):
    for index, material in room.materials.items():
        Bay(material, room.rows[index], folder).build()


class Bay:
    def __init__(self, mat, row, folder):
        self.dir = folder
        self.row = row
        self.g = mat.node_tree
        self.b = self.g.nodes.get("Principled BSDF").inputs

        self.uv = self.g.nodes.new('ShaderNodeTexCoord').outputs['UV']
        self.orig = self.g.nodes.new('ShaderNodeTexCoord').outputs['Object']

    def put(self, s, v):
        if isinstance(v, bpy.types.NodeSocket):
            self.g.links.new(v, s)
        elif s.type == 'RGBA':
            s.default_value = (v, v, v, 1) if isinstance(v, (float, int)) else (*v, 1)
        else:
            s.default_value = v

    def get(self, key):
        s = self.b[key]
        return s.links[0].from_socket if s.is_linked else s.default_value

    def math(self, k, *v):
        n = self.g.nodes.new('ShaderNodeMath')
        n.operation = k
        for s, a in zip(n.inputs, v):
            self.put(s, a)
        return n.outputs[0]

    def add(self, *v):
        a = v[0]
        for b in v[1:]:
            a = self.math('ADD', a, b)
        return a

    def mul(self, *v):
        a = v[0]
        for b in v[1:]:
            a = self.math('MULTIPLY', a, b)
        return a

    def smooth(self, x, a, b):
        n = self.g.nodes.new('ShaderNodeMapRange')
        n.interpolation_type = 'SMOOTHSTEP'
        for s, v in zip(n.inputs, [x, a, b, 0., 1.]):
            self.put(s, v)
        return n.outputs[0]

    def lin(self, a, b, x): return self.math('MULTIPLY_ADD', x, b, a)

    def scalar(self, k, v, lo=.08, hi=1.):
        self.put(self.b[k], self.math('MAXIMUM', lo, self.math('MINIMUM', hi, v)))

    def mix(self, a, b, t=1., mode='MULTIPLY'):
        n = self.g.nodes.new('ShaderNodeMixRGB')
        n.blend_type = mode
        for s, v in zip(n.inputs, [t, a, b]):
            self.put(s, v)
        return n.outputs[0]

    def split(self, x):
        n = self.g.nodes.new('ShaderNodeSeparateXYZ')
        self.put(n.inputs[0], x)
        return list(n.outputs)

    def vec(self, x, y, z=0.):
        n = self.g.nodes.new('ShaderNodeCombineXYZ')
        for s, v in zip(n.inputs, [x, y, z]):
            self.put(s, v)
        return n.outputs[0]

    def image(self, name, grey=True):
        im = bpy.data.images.load(str(self.dir/(name+'.png')), check_existing=True)
        if grey:
            im.colorspace_settings.name = 'Non-Color'
        return im

    def tex(self, name, uv=()):
        node = self.g.nodes.new('ShaderNodeTexImage')
        node.image = self.image('g_'+name)
        node.interpolation = 'Linear'
        if uv:
            self.put(node.inputs[0], self.vec(uv[0], self.lin(1., -1., uv[1])))
        return self.split(node.outputs['Color'])

    def normal(self, r, g, b=1.):
        n = self.g.nodes.new('ShaderNodeNormalMap')
        self.put(n.inputs[1], self.vec(self.lin(.5, .5, r), self.lin(.5, .5, g), b))
        self.put(self.b['Normal'], n.outputs[0])

    def bump(self, signal, depth):
        n = self.g.nodes.new('ShaderNodeBump')
        self.put(n.inputs['Height'], signal)
        self.put(n.inputs['Distance'], depth)
        if self.b['Normal'].is_linked:
            self.put(n.inputs['Normal'], self.get('Normal'))
        self.put(self.b['Normal'], n.outputs[0])

    def build(self):
        row, put, add, mul, tex, lin, mix = self.row, self.put, self.add, self.mul, self.tex, self.lin, self.mix
        mb = self.b
        x, y, z = self.split(self.orig)
        y = mul(-1., y)
        u, v, _ = self.split(self.uv)
        v = lin(1, -1, v)
        old = self.get('Base Color')
        if row['emission'] > 0:
            return
        if row['base'] and not row['normal'] and row['metallic'] == 0.:
            target = {.73: 'g_poster', .78: 'g_wall'}.get(row['roughness'])
            if target:
                for node in self.g.nodes:
                    if node.type == 'TEX_IMAGE' and node.image and node.image.name.startswith(row['base']):
                        node.image = self.image(target, False)
                if target == 'g_wall':
                    image = self.g.nodes.new('ShaderNodeTexImage')
                    image.image = self.image('g_wall_n')
                    n = self.g.nodes.new('ShaderNodeNormalMap')
                    put(n.inputs[1], image.outputs['Color'])
                    put(mb['Normal'], n.outputs[0])
            return
        if row['normal'] and row['metallic'] <= .3 and row['roughness'] == .9:
            a, b = mul(8., u), mul(8., v)
            def rot(p, q): return (add(mul(.8, p), mul(-.6, q)), add(mul(.6, p), mul(.8, q)))
            r, g, d = tex('mineral', (a, b))
            fr, fg, fd = tex('mineral', [mul(3.55, s) for s in rot(a, b)])
            finish, oil, cloud = tex('concrete')
            seep = tex('concrete', [lin(.146, .23, s) for s in rot(x, y)])[2]
            polished = self.smooth(add(mul(.55, seep), mul(.45, cloud), lin(.1024, -.16, finish)), .42, .70)
            stained = self.smooth(oil, .046, .34)
            pores = add(lin(-.39, .78, d), lin(-.56, 1.12, fd))
            strength = add(mul(.63, stained), mul(.15, polished),
                           mul(.17, lin(1, -1, self.smooth(self.split(old)[0], .023, .077))))
            albedo = mix(old, mix((.82, .83, .87), (.32, .27, .21), strength, 'MIX'))
            put(mb['Base Color'], mix(albedo, mul(self.math('MAXIMUM', .29, lin(1., 1., pores)), lin(.79, .4, cloud))))
            wear = self.math('MINIMUM', 1., add(mul(.63, polished), mul(.89, stained)))
            self.scalar('Roughness', add(lin(.085, .91, finish), mul(-.16, pores), mul(-.39, wear)), .235, .94)
            weight = lin(.61, -.32, wear)
            self.normal(mul(weight, add(lin(-1., 2., r), mul(.68, add(lin(-.8, 1.6, fr), lin(-.6, 1.2, fg))))),
                        mul(weight, add(lin(-1., 2., g), mul(.68, add(lin(.6, -1.2, fr), lin(-.8, 1.6, fg))))))
            self.bump(finish, .009)
            return
        # Аналог проекции по доминирующей оси грани в локальных метрах.
        nx, ny, nz = [self.math('ABSOLUTE', a) for a in self.split(
            self.g.nodes.new('ShaderNodeNewGeometry').outputs['Normal'])]
        flat = self.math('GREATER_THAN', nz, self.math('MAXIMUM', nx, ny))
        def select(a, b, t): return add(mul(a, lin(1., -1., t)), mul(b, t))
        h = select(y, x, self.math('LESS_THAN', nx, ny))
        h = select(h, x, flat)
        w = select(mul(-1, z), y, flat)
        dust = tex('mineral', (h, w))[2]
        streak = tex('concrete', (mul(.67, h), mul(.085, w)))[2]
        smudge = tex('concrete', (mul(.23, h), mul(.23, w)))[2]
        if row['base'] and not row['normal'] and row['metallic'] == 1:
            dent, rough, metal = tex('steel')
            soot = add(lin(.38, -.38, self.smooth(z, 0., 1.)), mul(.53, self.smooth(streak, .53, .81)))
            put(mb['Base Color'], mix(old, add(lin(.855, .25, dust), mul(-.46, soot))))
            self.scalar('Roughness', add(rough, mul(.1, soot), lin(.075, -.15, dust)), .22, .985)
            self.scalar('Metallic', mul(metal, lin(1., -.64, soot)), 0.)
            self.bump(dent, .004)
        elif row['normal'] and row['metallic'] <= .3:
            leak = add(mul(lin(1, -1, self.smooth(z, .02, lin(.39, .6, smudge))),
                       lin(.72, .57, streak)), mul(.36, self.smooth(streak, .5, .79)))
            shifted = mix(old, mix((.92, .95, .98), (.45, .40, .32), leak, 'MIX'))
            put(mb['Base Color'], mix(shifted, add(lin(.56, .38, dust), mul(.44, smudge))))
            self.scalar('Roughness', add(self.get('Roughness'), mul(-.105, leak), lin(.04, -.08, dust)), .56, .97)
            self.bump(dust, .0013)
        else:
            grime = mul(lin(.88, -.61, self.smooth(z, 0., .78)), self.smooth(smudge, .31, .71))
            put(mb['Base Color'], mix(old, add(lin(.895, .21, dust), mul(-.32, grime))))
            self.scalar('Roughness', add(self.get('Roughness'), mul(.18, grime), lin(.06, -.12, dust)), .105, .98)
            self.scalar('Metallic', mul(self.get('Metallic'), lin(1., -.43, grime)), 0.)
            self.bump(dust, .00065)
            # Локальные координаты обоих верстаков, как в GarageRole=4.
            def inside(v, half):
                return self.math("LESS_THAN", self.math("ABSOLUTE", v), half)
            north = mul(self.math("GREATER_THAN", y, 8.72), inside(add(x, 3.49), 2.421))
            east = mul(self.math("GREATER_THAN", x, 8.72), inside(add(y, -5.67), 2.421))
            along = select(add(y, -5.67), lin(-3.49, -1., x), north)
            depth = lin(10., -1., select(x, y, north))
            top = mul(add(north, east), inside(add(z, -.995), .002), flat, inside(add(depth, -.72), .551))
            ring = self.math('SQRT', add(self.math('POWER', add(along, -.7), 2.),
                                         self.math('POWER', add(depth, -.82), 2.)))
            oil = self.smooth(add(smudge, lin(-.095, .19, dust)), .32, .65)
            vise = self.smooth(self.math('ABSOLUTE', along), 1.62, 2.)
            rim = self.smooth(self.math('ABSOLUTE', add(ring, -.134)), .005, .023)
            residue = self.math('MINIMUM', 1., add(mul(oil, lin(.61, .28, vise)), lin(.62, -.62, rim)))
            cut = self.smooth(depth, 1.22, 1.27)
            paint = mix((.86, .83, .79), (.18, .12, .08), residue, 'MIX')
            board = mul(add(north, east), inside(add(depth, -.32), .002), inside(add(z, -1.73), .69))
            def square(v):
                t = lin(-.5, 1., self.math('FRACT', lin(.5, 25., v)))
                return mul(t, t)
            cell = self.math('SQRT', add(square(along), square(z)))
            hole = mul(board, lin(1, -1, self.smooth(cell, .074, .15)))
            put(mb['Base Color'], mix(mix(self.get('Base Color'), paint, top), lin(1., -.82, hole)))
            self.scalar('Roughness', add(self.get('Roughness'), mul(top, add(mul(-.18, residue), mul(-.21, cut)))))
            self.scalar('Metallic', mul(add(self.get('Metallic'), mul(top, cut, .42)), lin(1., -1., mul(top, residue))), 0.)
            self.bump(mul(-1., hole), .001)


def laminate(mat, opacity):
    # Ветровое стекло: видимое поглощение сохраняем в проходящем свете.
    # Отражение на воздушных границах больше не умножается на .34.
    g = mat.node_tree
    out = g.nodes.get('Material Output')
    fres = g.nodes.new('ShaderNodeFresnel')
    b = Bay(mat, None, None)
    m = b.math
    # Тонкая оболочка имеет воздух с обеих сторон. На оборотной
    # грани Cycles сам обращает IOR, компенсируем это для вида из салона.
    inside = g.nodes.new('ShaderNodeNewGeometry').outputs['Backfacing']
    b.put(fres.inputs['IOR'], m('ADD', 1.52, m('MULTIPLY', inside, 1./1.52-1.52)))
    f = fres.outputs[0]
    t = 1-opacity
    path = m('MULTIPLY', t, m('SUBTRACT', 1., f))
    trapped = m('MULTIPLY', t, f)
    secondary = m('DIVIDE', b.mul(f, path, path), m('SUBTRACT', 1., b.mul(trapped, trapped)))
    pair = m('ADD', f, secondary)
    clear = g.nodes.new('ShaderNodeBsdfTransparent')
    clear.inputs['Color'].default_value = (.955*t, .996*t, t, 1)
    refl = g.nodes.new('ShaderNodeBsdfAnisotropic')
    refl.inputs['Color'].default_value = (1, 1, 1, 1)
    refl.inputs['Roughness'].default_value = .056
    blend = g.nodes.new('ShaderNodeMixShader')
    g.links.new(pair, blend.inputs[0])
    # Только размеченные при запекании стёкла получают печатный слой.
    add, mul, smooth = b.add, b.mul, b.smooth
    def sub(a, c): return m('SUBTRACT', a, c)
    def ab(a): return m('ABSOLUTE', a)
    def greater(a, c): return m('GREATER_THAN', a, c)
    def less(a, c): return m('LESS_THAN', a, c)
    u, v, _ = b.split(b.uv)
    u = sub(u, 2.)
    v = sub(1., v)
    x, _, z = b.split(b.orig)
    nx, ny, _ = b.split(g.nodes.new('ShaderNodeTexCoord').outputs['Normal'])
    rear = mul(less(x, -.55), less(nx, -.35))
    face = add(rear, mul(greater(x, .08), greater(nx, .35)))
    bounds = mul(less(ab(sub(u, .5)), .50001), less(ab(sub(v, .5)), .50001))
    pane = mul(bounds, face, less(ab(ny), .3), greater(z, .8))
    dx = ab(sub(u, .5))
    dy = ab(sub(v, .49))
    qx = sub(mul(1.8, dx), .793)
    qy = sub(dy, .38)
    def square(a): return mul(a, a)
    edge = add(m('SQRT', add(square(m('MAXIMUM', qx, 0.)), square(m('MAXIMUM', qy, 0.)))),
               m('MINIMUM', m('MAXIMUM', qx, qy), 0.), -.07)
    ink = mul(pane, m('MAXIMUM', smooth(edge, -.002, .002), mul(.22, smooth(edge, -.023, 0.))))
    gap = mul(1./14., ab(sub(m('FRACT', mul(14., sub(v, .49))), .5)))
    bar = sub(1., smooth(ab(sub(dx, .466)), .0004, .0028))
    line = mul(less(dx, .466), .39, sub(1., smooth(gap, 0., .0032)))
    wire = mul(rear, pane, .87, sub(1., smooth(dy, .40, .41)), m('MAXIMUM', bar, line))
    lower = clear.outputs[0]
    for mask, col in [(ink, (.0021, .0024, .0027)), (wire, (.19, .071, .027))]:
        coat = g.nodes.new('ShaderNodeBsdfDiffuse')
        coat.inputs['Color'].default_value = (*col, 1.)
        layer = g.nodes.new('ShaderNodeMixShader')
        g.links.new(mask, layer.inputs[0])
        g.links.new(lower, layer.inputs[1])
        g.links.new(coat.outputs[0], layer.inputs[2])
        lower = layer.outputs[0]
    g.links.new(lower, blend.inputs[1])
    g.links.new(refl.outputs[0], blend.inputs[2])
    g.links.new(blend.outputs[0], out.inputs['Surface'])
