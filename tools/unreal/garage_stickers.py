"""Печать PosadkaInk поверх эмали в Cycles. Координаты и маска из VINYL в make_materials.py."""
import bpy
import numpy as np


def _atlas(path):
    size = 2048
    if path.stat().st_size != size * size * 4:
        raise ValueError(f"{path} — нужен атлас PosadkaInk 2048×2048 BGRA8 без заголовка")
    bgra = np.fromfile(path, np.uint8).reshape(size, size, 4)
    # Нижняя строка у bpy идёт первой. RGB остаётся предумноженным в sRGB
    # до билинейной фильтрации. CHANNEL_PACKED запрещает деление на альфу в Cycles.
    rgba = np.empty(bgra.shape, dtype=np.float32)
    rgba[:, :, :3] = bgra[::-1, :, 2::-1]
    rgba[:, :, 3] = bgra[::-1, :, 3]
    rgba *= 1 / 255
    image = bpy.data.images.new("PosadkaInk", size, size, alpha=True, float_buffer=True)
    image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = "CHANNEL_PACKED"
    image.pixels.foreach_set(rgba.ravel())
    image.update()
    return image


def _laminate(material, atlas):
    graph = material.node_tree
    node, link = graph.nodes.new, graph.links.new

    def set_inputs(item, *values):
        for target, source in zip(item.inputs, values):
            if isinstance(source, bpy.types.NodeSocket):
                link(source, target)
            else:
                target.default_value = source
        return item.outputs[0]

    def op(kind, *args):
        math = node("ShaderNodeMath")
        math.operation = kind
        return set_inputs(math, *args)

    def mul(a, b):
        return op("MULTIPLY", a, b)

    def sub(a, b):
        return op("SUBTRACT", a, b)

    def gt(a, b):
        return op("GREATER_THAN", a, b)

    def choose(flag, yes, no):
        return op("MULTIPLY_ADD", flag, sub(yes, no), no)

    def mix(weight, a, b, mode="MIX"):
        part = node("ShaderNodeMixRGB")
        part.blend_type = mode
        return set_inputs(part, weight, a, b)

    def split(vec):
        xyz = node("ShaderNodeSeparateXYZ")
        link(vec, xyz.inputs[0])
        return xyz.outputs

    def local(key):
        attr = node("ShaderNodeAttribute")
        attr.attribute_name = key
        return attr.outputs["Vector"]

    # В Reader оси Blender уже соответствуют (LocalCM.x, -LocalCM.y, LocalCM.z) / 100.
    # Проекция по интерполированной позиции не рвётся у стыка разных объектов.
    z, x, y = split(local("WrapPosition"))
    unit = node("ShaderNodeVectorMath")
    unit.operation = "NORMALIZE"
    nz, nx, ny = split(set_inputs(unit, local("WrapNormal")))
    sign = sub(1, mul(2, node("ShaderNodeNewGeometry").outputs["Backfacing"]))
    tint = node("ShaderNodeVertexColor")
    tint.layer_name = "Tint"
    shade = tint.outputs["Color"]
    red, green, blue = split(shade)
    roof = gt(y, .955)
    low = gt(1.385, y)
    post = mul(mul(roof, low), gt(op("ABSOLUTE", x), .5))
    dark = mul(roof, gt(.009, op("MAXIMUM", red, op("MAXIMUM", green, blue))))
    fade = node("ShaderNodeMapRange")
    fade.interpolation_type = "SMOOTHSTEP"
    gap = set_inputs(fade, red, .02, .56, 0, 1)
    mask = choose(dark, 1, mul(tint.outputs["Alpha"], gap))
    uv0 = node("ShaderNodeUVMap")
    uv0.uv_map = "UV0"
    hidden = gt(-.5, split(uv0.outputs["UV"])[0])

    top = op("MAXIMUM", sub(1, low), mul(gt(mul(ny, ny), .36), gt(y, .62)))
    side = gt(op("ABSOLUTE", nx), mul(.9, op("ABSOLUTE", nz)))
    inward = mul(sign, choose(side, mul(nx, x), mul(nz, z)))
    back = choose(top, gt(-.5, mul(sign, ny)), mul(gt(y, .52), gt(0, inward)))
    left, front = gt(x, 0), gt(z, 0)
    along, across = mul(z, 1 / 4.4), mul(x, 1 / 1.8)
    u = choose(top, along, choose(side, mul(along, sub(1, mul(2, left))),
                                  mul(across, sub(mul(2, front), 1))))
    v = choose(top, mul(-1, across), choose(side, mul(sub(.8, y), 1 / 1.4), mul(sub(.65, y), 1 / 1.1)))
    outside = gt(op("MAXIMUM", op("ABSOLUTE", u), op("ABSOLUTE", v)), .5)
    end = mul(sub(1, top), sub(1, side))
    width = sub(1, mul(.5, end))
    height = choose(top, .25, choose(side, .2734375, .203125))
    ox = mul(.5, mul(end, sub(1, front)))
    oy = choose(top, .546875, choose(side, mul(.2734375, sub(1, left)), .796875))

    def tile(q, origin, extent):
        # Ветка RAYTRACINGSHADER берёт mip 0 с защитой в полтекселя по контуру плитки.
        guard = .5 / 2048
        raw = op("MULTIPLY_ADD", q, extent, mul(.5, extent))
        return op("ADD", origin, op("MAXIMUM", guard, op("MINIMUM", raw, sub(extent, guard))))

    uv = set_inputs(node("ShaderNodeCombineXYZ"), tile(u, ox, width), sub(1, tile(v, oy, height)))
    tex = node("ShaderNodeTexImage")
    tex.image = atlas
    tex.interpolation = "Linear"
    tex.extension = "EXTEND"
    link(uv, tex.inputs["Vector"])
    opacity = tex.outputs["Alpha"]
    divisor = op("MAXIMUM", opacity, 1.e-8)

    def linear(channel):
        srgb = op("MINIMUM", 1, op("DIVIDE", channel, divisor))
        bright = op("POWER", op("MULTIPLY_ADD", srgb, 1 / 1.055, .055 / 1.055), 2.4)
        return choose(gt(.04045, srgb), mul(srgb, 1 / 12.92), bright)

    rgb = set_inputs(node("ShaderNodeCombineXYZ"), *map(linear, split(tex.outputs["Color"])))
    ink = mix(sub(1, roof), rgb, shade, "MULTIPLY")
    blocked = op("MAXIMUM", op("MAXIMUM", hidden, post), op("MAXIMUM", back, outside))
    coverage = mul(mul(opacity, mask), sub(1, blocked))

    # Прежние подключения сохраняются под плёнкой, включая блики частиц эмали.
    inputs = graph.nodes["Principled BSDF"].inputs
    for key, value in (("Base Color", ink), ("Metallic", .30), ("Roughness", .36),
                       ("Coat Weight", .54), ("Coat Roughness", .198)):
        target = inputs[key]
        base = target.links[0].from_socket if target.is_linked else (target.default_value,) * 3 + (1,)
        layer = (value, value, value, 1) if isinstance(value, float) else value
        link(mix(coverage, base, layer, "MULTIPLY" if key == "Metallic" else "MIX"), target)


def attach(vehicle, body, path):
    """Подключить один BGRA-атлас ко всем окрашиваемым панелям данной сборки."""
    paints = {mat for key, mat in vehicle.materials.items() if vehicle.rows[key]["type"] == "Paint"}
    slots = [slot for obj in body for slot in obj.material_slots if slot.material in paints]
    if not slots:
        raise ValueError("В сборке нет панелей с материалом Paint")
    atlas = _atlas(path)
    applied = {}
    for slot in slots:
        original = slot.material
        if original not in applied:
            copy = original.copy()
            _laminate(copy, atlas)
            applied[original] = copy
        slot.link = "OBJECT"
        slot.material = applied[original]
