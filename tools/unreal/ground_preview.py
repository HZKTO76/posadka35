"""Материалы почвы и травы для сверки P35M в Cycles. Шум Blender приближает поле UE."""
import json
import math


def place(file, models, meshes):
    if len(models) != 6:
        raise ValueError("Нужны шесть моделей наземного покрова")
    points = json.loads(file.read_text(encoding="utf-8"))
    for x, y, z, angle, width, height, kind in points:
        if type(kind) is not int or not 0 <= kind < len(models) or not all(
                math.isfinite(v) for v in (x, y, z, angle, width, height)) or min(width, height) <= 0:
            raise ValueError("Повреждена запись Flora")
        obj = meshes.place(models[kind], (x, -y, z), -angle)
        obj.scale = (width, width, height)


def shade(graph, bsdf, row, sample, mask, wet):
    node, link = graph.nodes.new, graph.links.new

    def feed(port, value):
        if hasattr(value, 'node'):
            link(value, port)
        else:
            port.default_value = value

    def calc(operation, *values):
        n = node("ShaderNodeMath")
        n.operation = operation
        for port, value in zip(n.inputs, values):
            feed(port, value)
        return n.outputs[0]

    def mul(a, b):
        return calc('MULTIPLY', a, b)

    def mix(weight, a, b, mode='MIX'):
        n = node("ShaderNodeMixRGB")
        n.blend_type = mode
        for port, value in zip(n.inputs, (weight, a, b)):
            feed(port, value)
        return n.outputs[0]

    def vec(value, scale):
        n = node("ShaderNodeVectorMath")
        n.operation = 'SCALE'
        link(value, n.inputs[0])
        feed(n.inputs['Scale'], scale)
        return n.outputs[0]

    def smooth(value, lo, hi):
        n = node("ShaderNodeMapRange")
        n.interpolation_type = 'SMOOTHSTEP'
        n.inputs[1].default_value = lo
        n.inputs[2].default_value = hi
        link(value, n.inputs[0])
        return n.outputs[0]

    def field(offset, *terms):
        result = offset
        for value, amount in terms:
            result = calc('MULTIPLY_ADD', value, amount, result)
        return result

    uv = node("ShaderNodeTexCoord").outputs["UV"]
    if row.get("meadow"):
        axis = node("ShaderNodeSeparateXYZ")
        link(uv, axis.inputs[0])
        tip = smooth(axis.outputs[1], .72, 1.)
        link(vec(mask, field(1.-.26*wet, (tip, -.23*(1.-.26*wet)))), bsdf["Base Color"])
        link(mul(row['roughness'], 1.-.27*wet), bsdf["Roughness"])
        return

    region = node("ShaderNodeSeparateXYZ")
    link(mask, region.inputs[0])
    mud, shade_mask, sand = region.outputs

    def noise(scale):
        n = node("ShaderNodeTexNoise")
        n.noise_dimensions = '2D'
        n.inputs["Scale"].default_value = scale
        n.inputs["Detail"].default_value = 2.
        link(uv, n.inputs["Vector"])
        return field(-.85, (n.outputs["Fac"], 1.7))

    def layer(base, normal, scale):
        coords = vec(uv, scale)
        color, relief = sample(base), sample(normal)
        relief[0].node.image.colorspace_settings.name = 'Non-Color'
        for tex in (color, relief):
            link(coords, tex[0].node.inputs['Vector'])
        return color['Color'], relief['Color']

    broad, patch, fine = noise(.145), noise(.61), noise(3.2)
    grass, gn = layer("base", "normal", 1.)
    yard, yn = layer("yardBase", "yardNormal", .27/.42)
    soil, sn = layer("mudBase", "mudNormal", .36/.42)
    hay = smooth(field(.5, (broad,.52), (patch,.35), (fine,.13), (shade_mask,-.19)), .35, .65)
    bare = smooth(field(0., (mud,1.), (patch,.73), (fine,.29)), .42, .6)
    turf = mix(hay, mix(1., grass, (.60,.84,.67,1.), 'MULTIPLY'),
               mix(1., yard, (.44,.43,.44,1.), 'MULTIPLY'))
    turf = vec(turf, field(1., (broad,.15), (patch,.31), (fine,.28)))
    earth = mix(1., soil, (.58,.54,.50,1.), 'MULTIPLY')
    beach = mix(.32, (.27,.23,.165,1.), soil)
    pigment = mix(sand, mix(bare, turf, earth), beach)
    pool = mul(mul(bare, field(1., (sand,-1.))),
               smooth(field(.49, (patch,.55), (fine,-.34)), .6, .68))
    water = mul(pool, max(0., (wet-.4)/.6))
    color = vec(pigment, field(1., (shade_mask,-.2)))
    color = vec(color, field(1.-.16*wet, (bare,-.24*wet)))
    link(vec(color, field(1., (water,-.49))), bsdf['Base Color'])
    link(calc("MAXIMUM", .15, field(.955-.185*wet, (bare,-.18*wet), (water,-.44))), bsdf['Roughness'])
    relief = node("ShaderNodeNormalMap")
    link(mix(sand, mix(bare, mix(hay, gn, yn), sn), sn), relief.inputs['Color'])
    link(field(1.-.13*wet, (water,-.83)), relief.inputs['Strength'])
    link(relief.outputs['Normal'], bsdf['Normal'])
