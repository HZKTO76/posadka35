"""Проверка P35M вне Unreal. Blender 4.3+, Cycles на двух потоках.

blender -b --factory-startup -t 2 --python-exit-code 1 -P tools/unreal/preview.py -- garage out.png
Вместо garage можно указать city. Работает в пустой фоновой сцене.
Для погоды: city out.png --weather blue.json --start 0 --denoise. JSON из
Tests/Weather.cpp можно дополнить флагом "brake": true для проверки стоп-сигналов.
"""
import argparse
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Vector, Matrix
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
try:
    import ground_preview
finally:
    sys.path.pop(0)


DEFAULT = Path(__file__).resolve().parents[2] / "unreal" / "Content" / "PosadkaData"
VERTEX = np.dtype([("p", "<3f4"), ("n", "<3f4"), ("uv", "<2f4"), ("rgba", "4u1")])
# Левосторонние сантиметры Unreal → правосторонние метры Blender.
AXIS = np.array([1, -1, 1], dtype=np.float32)
WRAP_ZONES = ("right", "back", "left", "front", "top")


def point(loc):
    return Vector(np.array(loc) * AXIS * .01)


def op(name, data):
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def vinyl(graph, atlases, tint, mix, falloff):
    """Проекция wrapShader из tune3d.js в шейдере Cycles, без разрывов внутри треугольника."""
    link = graph.links.new
    node = graph.nodes.new

    def calc(operation, *args):
        m = node("ShaderNodeMath")
        m.operation = operation
        for socket, arg in zip(m.inputs, args):
            if isinstance(arg, bpy.types.NodeSocket):
                link(arg, socket)
            else:
                socket.default_value = arg
        return m.outputs[0]

    def mul(a, b):
        return calc("MULTIPLY", a, b)

    def add(a, b):
        return calc("ADD", a, b)

    def sub(a, b):
        return calc("SUBTRACT", a, b)

    def gt(a, b):
        return calc("GREATER_THAN", a, b)

    def select(condition, yes, no):
        return calc("MULTIPLY_ADD", condition, sub(yes, no), no)

    def split(vec):
        xyz = node("ShaderNodeSeparateXYZ")
        link(vec, xyz.inputs[0])
        return xyz.outputs

    # Blender (вперёд, влево, вверх) → исходные оси Three.js. Нормаль и маску UV
    # интерполируем по вершинам, чтобы рисунок не менял зону при повороте машины.
    rest = node("ShaderNodeAttribute")
    rest.attribute_name = "WrapPosition"
    z, x, y = split(rest.outputs["Vector"])
    normal = node("ShaderNodeAttribute")
    normal.attribute_name = "WrapNormal"
    nz, nx, ny = split(normal.outputs["Vector"])
    flag = node("ShaderNodeAttribute")
    flag.attribute_name = "WrapMask"
    sign = sub(1, mul(2, node("ShaderNodeNewGeometry").outputs["Backfacing"]))
    norm2 = add(mul(ny,ny), add(mul(nx,nx), mul(nz,nz)))
    roof = gt(y, .955)
    low = gt(1.385, y)  # Высота «Сарая» минус скругление кромки крыши.
    post = mul(mul(roof, low), gt(calc("ABSOLUTE", x), .5))
    top = calc("MAXIMUM", sub(1, low), mul(gt(mul(ny,ny), mul(.36,norm2)), gt(y,.62)))
    side = gt(calc("ABSOLUTE", nx), mul(.9, calc("ABSOLUTE", nz)))
    back = select(top, gt(-.5, mul(sign,ny)), mul(gt(y,.52),
                  gt(0, mul(sign, select(side, mul(nx,x), mul(nz,z))))))

    # В атласе сверху вниз идут левый борт, правый, крыша и ряд с обоими бамперами.
    left, front = gt(x,0), gt(z,0)
    longitudinal = mul(z, 1/4.4)
    across = mul(x, 1/1.8)
    u = select(top, longitudinal, select(side, mul(longitudinal, sub(1,mul(2,left))),
                                        mul(across, sub(mul(2,front),1))))
    v = select(top, mul(-1,across), select(side, mul(sub(.8,y),1/1.4), mul(sub(.65,y),1/1.1)))
    outside = gt(calc("MAXIMUM", calc("ABSOLUTE", u), calc("ABSOLUTE", v)), .5)
    end = mul(sub(1,top), sub(1,side))
    width = sub(1, mul(.5,end))
    height = select(top, .25, select(side, .2734375, .203125))
    ox = mul(.5, mul(end, sub(1,front)))
    oy = select(top, .546875, select(side, mul(.2734375, sub(1,left)), .796875))
    guard = .5 / atlases[0][0].size[0]

    def tile(q, origin, extent):
        local = mul(add(q,.5), extent)
        return add(origin, calc("MAXIMUM", guard, calc("MINIMUM", local, sub(extent,guard))))

    uv = node("ShaderNodeCombineXYZ")
    link(tile(u,ox,width), uv.inputs[0])
    link(sub(1,tile(v,oy,height)), uv.inputs[1])
    # UV уже указывает на прямоугольник текущей зоны. Каждый рисунок читаем один раз,
    # даже если он используется на нескольких поверхностях.
    ink = opacity = None
    for image, zones in atlases:
        tex = node("ShaderNodeTexImage")
        tex.image = image
        tex.extension = 'CLIP'
        link(uv.outputs[0], tex.inputs["Vector"])
        if all(zones):
            ink, opacity = tex.outputs["Color"], tex.outputs["Alpha"]
            break
        r, b, l, f, t = zones
        active = select(top, t, select(side, select(left,l,r), select(front,f,b)))
        alpha = mul(tex.outputs["Alpha"], active)
        if ink is None:
            ink, opacity = tex.outputs["Color"], alpha
        else:
            ink = mix(active, ink, tex.outputs["Color"])
            opacity = add(opacity, alpha)

    # На тёмной крыше печать перекрывает заводской цвет. На дверях сохраняются тени швов.
    shade = tint.outputs["Color"]
    gap = falloff(split(shade)[0], .02, .56, 0, 1)
    coverage = select(roof, 1, mul(tint.outputs["Alpha"], gap))
    visible = sub(1, calc("MAXIMUM", post, calc("MAXIMUM", back, outside)))
    alpha = mul(mul(opacity, flag.outputs["Fac"]), mul(visible, coverage))
    ink = mix(sub(1,roof), ink, shade, "MULTIPLY")
    return ink, alpha


def ramp(low, high, values):
    t = np.clip((values-low)/(high-low), 0, 1)
    return t*t*(3-2*t)


def bite(t):
    return np.abs((t % 1)*2-1)-1


def wear_surface(graph, bsdf, glass):
    """Линии трещин и царапин из CRASH_WEAR в исходных сантиметрах панелей."""
    key = 'Остекление' if glass else 'Грунт'
    img = bpy.data.images.get(key)
    if not img:
        w, h = 2304, 896
        img = bpy.data.images.new(key, width=w, height=h, float_buffer=True)
        img.colorspace_settings.name = 'Non-Color'
        z, x = np.ogrid[:h, :w]
        x = ((x.astype(np.float32)+.5)*450/w)-225
        z = (z.astype(np.float32)+.5)*170/h
        if glass:
            x = (x+39)%78-39
            z = z - np.where(z>92, 113., 69.)
            lines = ((z-.43*x, x, .102, .267, .22, 1-ramp(29,38,np.abs(x))),
                     (x+.53*z, z, .146, .312, .16, 1),
                     (z+.72*x, x, .163, .343, .10, (x>0)*(1-ramp(12,22,x))))
        else:
            lines = [(z-base-slope*x, x, a, b, width, ramp(.08,.55,1+bite(x*c)))
                     for base,slope,a,b,c,width in ((34.5,.013,.036,.18,.023,.17),
                         (61,-.045,.054,.16,.014,.14),(62.2,-.043,.049,.13,.032,.08))]
        mask = np.zeros((h,w), np.float32)
        for d, t, a, b, size, fall in lines:
            offset = (1.35 if glass else .31)*bite(t*a) - (.63 if glass else .15)*bite(t*b)
            radius = max(.22, size)
            mask = np.maximum(mask, np.maximum(0, 1-np.abs(d+offset)/radius)*size/radius*fall)
        rgba = np.ones((h,w,4), np.float32)
        rgba[:, :, :3] = mask[:, :, None]
        img.pixels.foreach_set(rgba.ravel())
        img.update()
    link = graph.links.new
    def attr(name, output):
        node = graph.nodes.new('ShaderNodeAttribute')
        node.attribute_name = name
        return node.outputs[output]
    tex = graph.nodes.new('ShaderNodeTexImage')
    tex.image = img
    link(attr('PanelUV','Vector'), tex.inputs['Vector'])
    def amount(a,b):
        mul = graph.nodes.new('ShaderNodeMath')
        mul.operation = 'MULTIPLY_ADD'
        link(tex.outputs['Color'], mul.inputs[0])
        mul.inputs[1].default_value = b
        mul.inputs[2].default_value = a
        result = graph.nodes.new('ShaderNodeMath')
        result.operation = 'MULTIPLY'
        link(attr('Strain','Fac'), result.inputs[0])
        link(mul.outputs[0], result.inputs[1])
        return result.outputs[0]
    def over(slot, weight, value):
        node = graph.nodes.new('ShaderNodeMixRGB')
        link(weight, node.inputs[0])
        if bsdf[slot].is_linked:
            link(bsdf[slot].links[0].from_socket, node.inputs[1])
        else:
            node.inputs[1].default_value = (bsdf[slot].default_value,)*3+(1.,)
        node.inputs[2].default_value = (*value,1.)
        link(node.outputs[0], bsdf[slot])
    rough = amount(.14,.76) if glass else amount(.18,.46)
    over('Roughness',rough,(1.,)*3)
    over('Alpha' if glass else 'Coat Roughness',rough,(1.,)*3)
    over('Base Color',rough if glass else amount(0,.87),(.70,.79,.83) if glass else (.34,.36,.38))


def surface(index, row, source, atlases=None, wrap_opacity=1, stickers=None):
    mat = bpy.data.materials.new(f"MI_{index}")
    mat.use_nodes = True
    graph = mat.node_tree
    link = graph.links.new
    bsdf = graph.nodes.get("Principled BSDF").inputs
    bsdf["Roughness"].default_value = row["roughness"]
    bsdf["Metallic"].default_value = row["metallic"]
    bsdf["Emission Strength"].default_value = row["emission"]
    color = graph.nodes.new("ShaderNodeVertexColor")
    color.layer_name = "Tint"
    rgb = color.outputs["Color"]

    def sample(key):
        tex = graph.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(str(source / "textures" / (row[key] + ".png")), check_existing=True)
        return tex.outputs

    if row["base"]:
        base = sample("base")
        mix = graph.nodes.new("ShaderNodeMixRGB")
        mix.blend_type = 'MULTIPLY'
        mix.inputs[0].default_value = 1
        link(rgb, mix.inputs[1])
        link(base["Color"], mix.inputs[2])
        rgb = mix.outputs[0]
    if row["type"] == "Surface" and not row["base"] and not row["normal"]:
        attr = graph.nodes.new('ShaderNodeAttribute')
        attr.attribute_name = "P35Finish"
        components = graph.nodes.new('ShaderNodeSeparateXYZ')
        link(attr.outputs["Vector"], components.inputs[0])
        for i,channel in enumerate(("Roughness", "Metallic")):
            link(components.outputs[i], bsdf[channel])
    if row["type"] == "Paint":
        # В Blender материал повторяет слои краски. Для проверки масштаба
        # вкраплений используем ячейки Voronoi вместо функции HLSL из UE.
        def mix(weight, a, b, mode="MIX"):
            effect = graph.nodes.new("ShaderNodeMixRGB")
            effect.blend_type = mode
            for socket, value in zip(effect.inputs, (weight, a, b)):
                if isinstance(value, bpy.types.NodeSocket):
                    link(value, socket)
                else:
                    socket.default_value = value
            return effect.outputs[0]

        def product(a, b):
            math_node = graph.nodes.new("ShaderNodeMath")
            math_node.operation = "MULTIPLY"
            link(a, math_node.inputs[0])
            if isinstance(b, bpy.types.NodeSocket):
                link(b, math_node.inputs[1])
            else:
                math_node.inputs[1].default_value = b
            return math_node.outputs[0]

        mask = color.outputs["Alpha"]
        rgb = mix(mask, rgb, (*row["paintColor"], 1), "MULTIPLY")
        coat = product(mask, row["clearCoat"])
        coat_rough = row["clearCoatRoughness"]
        dust = graph.nodes.new("ShaderNodeTexVoronoi")
        dust.inputs["Scale"].default_value = 320
        link(graph.nodes.new("ShaderNodeTexCoord").outputs["Object"], dust.inputs["Vector"])
        size = graph.nodes.new("ShaderNodeMapRange")
        size.inputs["From Min"].default_value = .08
        size.inputs["From Max"].default_value = .32
        size.inputs["To Min"].default_value = .52 * row["flakeStrength"]
        size.inputs["To Max"].default_value = 0
        link(dust.outputs["Distance"], size.inputs["Value"])
        # Как в M_Paint, усиливаем блик лишь в части ячеек. Убираем мерцание на дальнем
        # и скользящем плане по оценке проекции одного пикселя в локальную сетку.
        def falloff(signal, lo, hi, begin, end):
            remap = graph.nodes.new("ShaderNodeMapRange")
            remap.interpolation_type = 'SMOOTHSTEP'
            for field, val in zip(("From Min", "From Max", "To Min", "To Max"), (lo, hi, begin, end)):
                remap.inputs[field].default_value = val
            link(signal, remap.inputs["Value"])
            return remap.outputs["Result"]
        fleck = falloff(dust.outputs["Color"], .53, .79, 0, 1)
        depth = graph.nodes.new("ShaderNodeCameraData").outputs["View Z Depth"]
        facing = graph.nodes.new("ShaderNodeLayerWeight").outputs["Facing"]
        near = falloff(depth, 1.55, 6.42, 1, 0)
        grazing = falloff(facing, .45, .88, 1, .12)
        grain = product(product(mask, size.outputs["Result"]), product(fleck, product(near, grazing)))
        rgb = mix(grain, rgb, (.51, .51, .51, 1))

        def grey(v):
            return (v, v, v, 1)

        def layer(fixed, paint, sparkle):
            value = mix(mask, grey(fixed), grey(paint))
            return mix(grain, value, grey(sparkle))

        metal = layer(.12, row["metallic"], 1)
        rough = layer(.4, row["roughness"], .085)
        coating = grey(coat_rough)
        for sheets, strength in ((atlases, wrap_opacity), (stickers, 1)):
            if not sheets:
                continue
            ink, alpha = vinyl(graph, sheets, color, mix, falloff)
            alpha = product(alpha, strength)
            rgb = mix(alpha, rgb, ink)
            metal = mix(alpha, metal, grey(.30), "MULTIPLY")
            rough = mix(alpha, rough, grey(.36))
            coat = mix(alpha, coat, grey(.54))
            coating = mix(alpha, coating, grey(.198))
        if atlases or stickers:
            link(coating, bsdf["Coat Roughness"])
        else:
            bsdf["Coat Roughness"].default_value = coat_rough
        link(metal, bsdf["Metallic"])
        link(rough, bsdf["Roughness"])
        link(coat, bsdf["Coat Weight"])
    if row["type"] in ("RimFace", "RimLip"):
        tint = graph.nodes.new("ShaderNodeMixRGB")
        tint.blend_type = "MULTIPLY"
        tint.inputs[0].default_value = 1
        link(rgb, tint.inputs[1])
        tint.inputs[2].default_value = (*row["rimColor"], 1)
        rgb = tint.outputs[0]
        bsdf["Coat Weight"].default_value = row["clearCoat"]
        bsdf["Coat Roughness"].default_value = row["clearCoatRoughness"]
    if row.get("canopy"):
        rain = getattr(surface, "wet", 0.)
        pigment = graph.nodes.new("ShaderNodeVectorMath")
        pigment.operation = 'SCALE'
        pigment.inputs["Scale"].default_value = 1. - .20 * rain
        link(rgb, pigment.inputs[0])
        rgb = pigment.outputs[0]
        bsdf["Roughness"].default_value = .83 - .28 * rain
        # Мягкий свет сквозь лист. Маска остаётся на обоих шейдерах.
        bsdf["Subsurface Weight"].default_value = .08
        bsdf["Subsurface Scale"].default_value = .002
    link(rgb, bsdf["Base Color"])
    link(rgb, bsdf["Emission Color"])
    if row["normal"]:
        tex = sample("normal")
        # PNG экспортируется в соглашении OpenGL, как и в Blender.
        tex[0].node.image.colorspace_settings.name = 'Non-Color'
        normal = graph.nodes.new("ShaderNodeNormalMap")
        link(tex["Color"], normal.inputs["Color"])
        link(normal.outputs["Normal"], bsdf["Normal"])
    if row.get("ground") or row.get("meadow"):
        ground_preview.shade(graph, bsdf, row, sample, color.outputs["Color"], getattr(surface, "wet", 0.))
    if row["type"] in ("Glass", "Cutout"):
        opacity = graph.nodes.new("ShaderNodeMath")
        opacity.operation = 'MULTIPLY'
        opacity.inputs[0].default_value = row["opacity"]
        opacity.inputs[1].default_value = 1
        if row["base"]:
            link(base["Alpha"], opacity.inputs[1])
        if row["type"] == "Cutout":
            mask = graph.nodes.new("ShaderNodeMath")
            mask.operation = 'GREATER_THAN'
            mask.inputs[1].default_value = .30 if row.get("canopy") else .33
            link(opacity.outputs[0], mask.inputs[0])
            opacity = mask
        link(opacity.outputs[0], bsdf["Alpha"])
    elif row["type"] == "Surface":
        geo = graph.nodes.new("ShaderNodeNewGeometry")
        front = graph.nodes.new("ShaderNodeMath")
        front.operation = 'SUBTRACT'
        front.inputs[0].default_value = 1
        link(geo.outputs["Backfacing"], front.inputs[1])
        link(front.outputs[0], bsdf["Alpha"])
    if getattr(surface, "impact", False) and row["type"] in ("Glass", "Paint"):
        wear_surface(graph, bsdf, row["type"]=="Glass")
    return mat


class Reader:
    def __init__(self, source):
        self.root = source
        self.rows = json.loads((source / "materials.json").read_text())
        self.materials = {}
        self.meshes = {}

    def read(self, key):
        vertices, indices, groups, slots = [], [], [], []
        slot_ids = []
        offset = 0
        has_paint = False
        with (self.root / "meshes" / (key + ".p35")).open("rb") as f:
            magic, version, count = struct.unpack("<4sII", f.read(12))
            if magic != b"P35M" or version != 1 or not count:
                raise ValueError(key)
            for group in range(count):
                mid, nv, ni = struct.unpack("<3I", f.read(12))
                v = np.fromfile(f, VERTEX, nv)
                ix = np.fromfile(f, "<u4", ni)
                if len(v) != nv or len(ix) != ni or not ni or ni % 3 or ix.max() >= nv:
                    raise ValueError((key, group, nv, ni))
                if mid not in self.materials:
                    self.materials[mid] = surface(mid, self.rows[mid], self.root)
                has_paint |= self.rows[mid]["type"] == "Paint"
                slots.append(self.materials[mid])
                slot_ids.append(mid)
                vertices.append(v)
                indices.append(ix + offset)
                groups.append(np.full(ni // 3, group, dtype=np.int32))
                offset += nv
            if f.read(1):
                raise ValueError(f"Лишние данные {key}")
        v, ix = np.concatenate(vertices), np.concatenate(indices).astype(np.int32)
        vertex_counts = [len(part) for part in vertices]
        del vertices, indices
        mesh = bpy.data.meshes.new(key)
        for material in slots:
            mesh.materials.append(material)
        mesh.vertices.add(len(v))
        mesh.vertices.foreach_set("co", (v["p"] * AXIS * .01).ravel())
        mesh.loops.add(len(ix))
        mesh.loops.foreach_set("vertex_index", ix)
        mesh.polygons.add(len(ix) // 3)
        mesh.polygons.foreach_set("loop_start", np.arange(0, len(ix), 3, dtype=np.int32))
        mesh.polygons.foreach_set("material_index", np.concatenate(groups))
        mesh.polygons.foreach_set("use_smooth", np.ones(len(ix) // 3, dtype=bool))
        mesh.update(calc_edges=True)
        finish = np.zeros((len(v),3),dtype=np.float32)
        offset = 0
        for group,vertices_in_group in enumerate(vertex_counts):
            row = self.rows[slot_ids[group]]
            target = finish[offset:offset+vertices_in_group,:2]
            target[:] = (row['roughness'],row['metallic'])
            if row["type"]=="Surface" and not row["base"] and not row["normal"]:
                pair = -12.-v["uv"][offset:offset+vertices_in_group]
                valid = ((pair >= -.001) & (pair <= 1.001)).all(axis=1)
                target[valid] = np.clip(pair[valid],(.045,0.),1.)
            offset += vertices_in_group
        param = mesh.attributes.new("P35Finish", "FLOAT_VECTOR", "POINT")
        param.data.foreach_set("vector",finish.ravel())
        v["uv"][:, 1] = 1 - v["uv"][:, 1]
        mesh.uv_layers.new(name="UV0").data.foreach_set("uv", v["uv"][ix].ravel())
        color = mesh.color_attributes.new("Tint", "FLOAT_COLOR", "POINT")
        color.data.foreach_set("color", (v["rgba"].astype(np.float32) / 255).ravel())
        if has_paint:
            rest = mesh.attributes.new("WrapPosition", "FLOAT_VECTOR", "POINT")
            rest.data.foreach_set("vector", (v["p"] * AXIS * .01).ravel())
            n = mesh.attributes.new("WrapNormal", "FLOAT_VECTOR", "POINT")
            n.data.foreach_set("vector", (v["n"] * AXIS).ravel())
            mask = mesh.attributes.new("WrapMask", "FLOAT", "POINT")
            mask.data.foreach_set("value", (v["uv"][:, 0] >= -.5).astype(np.float32))
        mesh.normals_split_custom_set_from_vertices(v["n"] * AXIS)
        return mesh

    def place(self, key, loc, yaw=0, size=1):
        if not key:
            return
        if key not in self.meshes:
            self.meshes[key] = self.read(key)
        obj = op(key, self.meshes[key])
        obj.location = loc
        obj.rotation_euler.z = yaw
        obj.scale = (size, size, size)
        return obj


def lighting(scene, city, center, orient):
    scene.world = bpy.data.worlds.new("Освещение проверки")
    if city:
        scene.world.use_nodes = True
        graph = scene.world.node_tree
        sky = graph.nodes.new('ShaderNodeTexSky')
        sky.sky_type = 'NISHITA'
        sky.sun_disc = False
        sky.sun_elevation = math.radians(26)
        sky.sun_rotation = math.radians(45)
        sky.altitude = 150
        bg = graph.nodes.get("Background")
        bg.inputs["Strength"].default_value = .27
        graph.links.new(sky.outputs[0], bg.inputs["Color"])
        light = bpy.data.lights.new("Солнце", 'SUN')
        light.energy, light.angle, light.color = 4.3, .027, (1, .82, .62)
        sun = op("Солнце", light)
        sun.rotation_euler = (orient @ Vector((.6, -.85, -.65))).to_track_quat('-Z', 'Y').to_euler()
    else:
        scene.world.color = (.015, .022, .036)
        def soft(xyz, target, watts, width, height, color):
            light = bpy.data.lights.new("Светильник", 'AREA')
            light.shape = 'RECTANGLE'
            light.energy, light.size, light.size_y, light.color = watts, width, height, color
            area = op("Светильник", light)
            area.location = center + orient @ Vector(xyz)
            area.rotation_euler = (orient @ (Vector(target) - Vector(xyz))).to_track_quat('-Z', 'Y').to_euler()
        soft((.6, 1.6, 4.25), (0, 0, 0), 460, 4, .36, (1, .92, .77))
        soft((2.6, -3.4, 3.8), (1, 0, .4), 555, 3.8, 1.65, (.61, .8, 1))
        soft((-2, -2.5, 3.4), (0, 0, .95), 340, 3.1, .42, (.6, .81, 1))
        soft((-5.6, 4.9, 2.96), (-7.6, 4.2, 1), 320, 3.5, .45, (.64, .89, 1))
        soft((-4.5, -3.9, 3.3), (-7.8, -4, 1), 330, 1.8, .4, (1, .6, .28))
        soft((-2.5, -3.5, 1.92), (.35, .6, 1.07), 160, 3.8, .32, (.6, .78, 1))
        soft((3.8, 2.5, 2.6), (1, 0, .7), 95, 2.4, 2, (1, .87, .68))


class Bonnet:
    """Капот вращается на задней кромке. Угол и ракурс задаёт PosadkaPerformance.h."""
    def __init__(self):
        self.lid = self.bay = None
        self.modules = {}
        self.installed = {}

    def select(self, angle, levels):
        for key, level in levels.items():
            for index, obj in enumerate(self.modules[key]):
                obj.hide_render = (self.lid is not None and angle <= 0) or index != level

    def apply(self, angle, center, orient):
        if not self.lid:
            return
        hinge = Vector((.82,0,.96))
        rot = Matrix.Rotation(-math.radians(angle), 3, 'Y')
        self.lid.location = center + orient @ (hinge - rot @ hinge)
        self.lid.rotation_mode = 'QUATERNION'
        self.lid.rotation_quaternion = (orient @ rot).to_quaternion()
        self.bay.hide_render = angle <= 0


class Suspension:
    """Сантиметры и углы из Tests/Ride.cpp. Диски и суппорты сидят на одной ступице."""
    def __init__(self):
        self.body, self.wheels = [], []

    def apply(self, values, center, orient, pivot_cm=28.08):
        if len(values) != 18:
            raise ValueError('В строке --ride нужны высота, наклон и четыре позы ступиц')
        drop, pitch = values[:2]
        pivot = Vector((0,0,pivot_cm*.01))
        tilt = Matrix.Rotation(-pitch, 3, 'Y')
        anchor = center + orient @ (pivot - tilt @ pivot - Vector((0,0,drop*.01)))
        rotation = (orient @ tilt).to_quaternion()
        for obj in self.body:
            obj.location = anchor
            obj.rotation_mode = 'QUATERNION'
            obj.rotation_quaternion = rotation
        for obj,corner,hub,offset in self.wheels:
            start = 2 + corner*4
            side,lift,camber,angle = values[start:start+4]
            frame = orient @ Matrix.Rotation(-angle,3,'Z') @ Matrix.Rotation(-camber,3,'X')
            obj.location = center + orient @ (hub + point((0,side,lift))) + frame @ offset
            obj.rotation_mode = 'QUATERNION'
            obj.rotation_quaternion = frame.to_quaternion()


def customise(meshes, car, center, orient, yaw, spec, stamp_file=None, ride=None, hood=None):
    """Повторяем правила PosadkaStyle для сверки реальных P35M без редактора."""
    catalog = car["custom"]
    slots = catalog["menu"] + catalog["slots"] + catalog["wheelMenu"]
    menus = {s["id"]: s["options"] for s in slots}
    wheels = {s["id"] for s in slots if "axles" in s}
    choices = dict.fromkeys(menus, 0)
    modules = dict.fromkeys(catalog.get("motor", {}), 0)
    pairs = [{}, {}]
    opacity = 100
    wraps = dict.fromkeys(WRAP_ZONES, 0)
    for token in spec.split(","):
        key, value = token.split("=")
        key, _, suffix = key.partition(".")
        index = int(value)
        if key in modules and not suffix and 0 <= index < len(catalog["motor"][key]):
            modules[key] = index
            continue
        if key == "wrapOpacity" and not suffix and 0 <= index <= 100:
            opacity = index
            continue
        if key not in menus or not 0 <= index < len(menus[key]):
            raise ValueError(token)
        if key == "wrap":
            if suffix and suffix not in wraps:
                raise ValueError(token)
            for zone in ((suffix,) if suffix else WRAP_ZONES):
                wraps[zone] = index
        elif key in wheels:
            if suffix not in ("", "front", "rear"):
                raise ValueError(token)
            for i, axle in enumerate(("front", "rear")):
                if not suffix or suffix == axle:
                    pairs[i][key] = index
        elif suffix:
            raise ValueError(token)
        elif key == "kit":
            choices.update(menus[key][index]["parts"])
        else:
            choices[key] = index

    def matches(rule, parts):
        return all(parts[k] == v for k, v in rule["when"].items())

    def linear(key, index):
        color = bytes.fromhex(menus[key][index]["color"])
        return [x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4 for x in (v/255 for v in color)]

    finish = menus["finish"][choices["finish"]]["finish"]
    atlases = []
    paints = {}
    for index in dict.fromkeys(wraps.values()):
        if not index or not opacity:
            continue
        name = menus["wrap"][index]["atlas"]
        atlas = bpy.data.images.load(str(meshes.root / "textures" / (name+".png")), check_existing=True)
        atlas.alpha_mode = "STRAIGHT"
        atlas.colorspace_settings.name = "sRGB"
        atlases.append((atlas, tuple(int(wraps[zone] == index) for zone in WRAP_ZONES)))

    stickers = []
    if stamp_file:
        layer = bpy.data.images.load(str(stamp_file.resolve()), check_existing=True)
        layer.alpha_mode = "STRAIGHT"
        layer.colorspace_settings.name = "sRGB"
        stickers.append((layer, (1, 1, 1, 1, 1)))

    def panel(model):
        # Плёнку получает только эмаль машины игрока. Общие материалы сцены не меняем.
        obj = meshes.place(model, center, yaw)
        if obj and ride:
            ride.body.append(obj)
        if obj and hood and model.startswith("mod_hood_"):
            if model == "mod_hood_6":
                hood.bay = obj
            else:
                hood.lid = obj
        if not obj or not (atlases or stickers or choices["color"] or finish):
            return
        for slot in obj.material_slots:
            mid = int(slot.material.name.split("_")[1])
            if meshes.rows[mid]["type"] != "Paint":
                continue
            if mid not in paints:
                row = meshes.rows[mid].copy()
                if choices["color"]:
                    row["paintColor"] = linear("color", choices["color"])
                if finish:
                    row.update(zip(("roughness","metallic","clearCoat","clearCoatRoughness","flakeStrength"), finish))
                paints[mid] = surface(mid, row, meshes.root, atlases, opacity/100, stickers)
            slot.link = "OBJECT"
            slot.material = paints[mid]

    panel(catalog["base"])
    if catalog.get("steering"):
        panel(catalog["steering"])
    for slot in catalog["slots"]:
        key = slot["id"]
        if key in wheels:
            for corner, wheel in enumerate(car["wheels"]):
                axle = corner//2
                parts = {**choices, **pairs[axle]}
                opt = slot["options"][parts[key]]
                delta = sum(r["offset"] for r in catalog["track"] if r["axle"] == axle and matches(r, parts))
                hub = point(wheel["position"])
                hub.y += (-1 if corner % 2 else 1)*delta
                if "hubs" in opt:
                    delta += sum(r["offset"] for r in catalog["hubOffsets"] if matches(r, parts))
                anchor = point(wheel["position"])
                anchor.y += (-1 if corner % 2 else 1)*delta
                model = opt["bySize"][parts["rimSize"]][corner]
                obj = meshes.place(model, center + orient @ anchor, yaw)
                if obj and ride:
                    ride.wheels.append((obj,corner,hub,anchor-hub))
                # Обе пары используют один ресурс, но получают отдельные экземпляры краски.
                if key == "rims":
                    for slot_mat in obj.material_slots:
                        mid = int(slot_mat.material.name.split("_")[1])
                        row = meshes.rows[mid]
                        channel = {"RimFace":"rimFace", "RimLip":"rimLip"}.get(row["type"])
                        if channel and parts[channel]:
                            slot_mat.link = "OBJECT"
                            slot_mat.material = surface(mid, dict(row, rimColor=linear(channel, parts[channel])), meshes.root)
        else:
            opt = slot["options"][choices[key]]
            model = next((r["mesh"] for r in opt.get("fits", []) if matches(r, choices)), opt["mesh"])
            panel(model)
    if hood and hood.lid:
        panel(menus["hood"][6]["mesh"])
    if hood or choices["hood"] == 6:
        for key, level in modules.items():
            names = catalog["motor"][key]
            if hood:
                hood.modules[key] = [meshes.place(name, center, yaw) for name in names]
                hood.installed[key] = level
            else:
                panel(names[level])


def motor_pose(rear, front):
    """Преобразование по опорам между 108 и 151 см из M_CrashSurface."""
    limit = np.array([10, 10, 7])
    axis = np.array([43, 0, 0]) + np.clip(front-rear, -limit, limit)
    x, y, z = axis / np.linalg.norm(axis)
    skew = np.array([[0., -y, -z], [y, 0., 0.], [z, 0., 0.]])
    rotation = np.eye(3) + skew + skew @ skew / (1 + x)
    return rotation, (rear+front)*.5


class Collision:
    """Те же смещения, градиенты нормалей и оси, что в C++ Field и материале Unreal."""
    def __init__(self, file, meshes, car, orient):
        layout = (4, 16, 16, 32, 4)
        frames = np.memmap(file, mode='r', dtype='<f4').reshape((-1, *layout))
        self.frames, self.panels, self.hubs = frames, [], []
        self.orient = orient
        for key, mesh in meshes.meshes.items():
            if not (key == 'saray_base' or key.startswith('mod_')):
                continue
            if key.startswith(('mod_tyre_', 'mod_rims_', 'mod_caliper_', 'mod_disc_')):
                continue
            n = len(mesh.vertices)
            p = np.empty((n, 3), np.float32)
            mesh.vertices.foreach_get('co', p.ravel())
            v = np.empty_like(p)
            # Нормали исходного экспорта, до объединения швов в Blender.
            offset = 0
            glass = np.zeros(n, dtype=bool)
            motor = np.zeros(n, dtype=bool)
            with (meshes.root / 'meshes' / (key+'.p35')).open('rb') as f:
                groups = struct.unpack('<4sII', f.read(12))[2]
                for _ in range(groups):
                    mid, nv, ni = struct.unpack('<3I', f.read(12))
                    glass[offset:offset+nv] = meshes.rows[mid]['type']=='Glass'
                    verts = np.fromfile(f, VERTEX, nv)
                    v[offset:offset+nv] = verts['n']
                    if meshes.rows[mid]['type']=='Surface':
                        motor[offset:offset+nv] = verts['rgba'][:,3]==0
                    offset += nv
                    f.seek(ni*4, 1)
            assert offset == n
            x, y, z = (p * AXIS * 100).T
            side = np.abs(v[:,1])>np.maximum(np.abs(v[:,0]),np.abs(v[:,2]))
            u = np.where(glass, np.where(side,x-16,y), np.where((np.abs(y)>55)&(np.abs(v[:,1])>.4),x,-220))
            uv = np.column_stack(((u+225)/450, z/170, np.zeros_like(z)))
            mesh.attributes.new('PanelUV','FLOAT_VECTOR','POINT').data.foreach_set('vector',uv.ravel())
            mesh.attributes.new('Strain','FLOAT','POINT')
            t = (x+.23*z+.14*y)/27+.20*np.sin(.092*y+.061*z)
            w = (y+.31*z)/21+.16*np.sin(.11*x)
            direction = np.column_stack((.35*np.sign(x)*ramp(162,208,np.abs(x)),
                          np.sign(y)*ramp(40,80,np.abs(y)), .35+.65*ramp(40,80,z)))
            direction[glass] = 0
            fold = direction*(2.3*(bite(t)+.5)+1.35*(bite(w)+.5))[:,None]
            a, b = np.sign((t%1)-.5), np.sign((w%1)-.5)
            turn = np.sum(v*direction,axis=1)[:,None]*np.column_stack((.28*a,.17*b,.065*a))
            self.panels.append((mesh,p,v,self.coords(p*AXIS*100),fold,turn,motor if motor.any() else None))
        self.supports = self.coords(np.array([[108.,0.,680/15],[151.,0.,680/15]]))
        hubs = np.array([w['position'] for w in car['wheels']], dtype=np.float32)
        hubs[:, 0] += np.sign(hubs[:, 0])*12
        hubs[:, 2] += 15
        self.hub_coords = self.coords(hubs)
        for obj in bpy.context.scene.objects:
            if obj.name.startswith(('mod_tyre_', 'mod_rims_', 'mod_caliper_', 'mod_disc_')):
                self.hubs.append((obj, obj.location.copy(), obj.rotation_euler.z))

    @staticmethod
    def coords(p):
        stop = np.array([31, 15, 15], np.float32)
        pos = np.clip((p+[225, 100, 0]) * stop / [450, 200, 170], 0, stop)
        ijk = np.minimum(pos.astype(np.int32), [30, 14, 14])
        index = (ijk @ [1, 32, 512]).astype(np.int32)
        x, y, z = (pos-ijk).astype(np.float32).T
        return [(index + i + 32*j + 512*k,
                 ((x if i else 1-x) * (y if j else 1-y) * (z if k else 1-z))[:, None])
                for k in range(2) for j in range(2) for i in range(2)]

    def apply(self, index, center):
        field = np.asarray(self.frames[index]).astype(np.float16).astype(np.float32)
        field = field.reshape(4, -1, 4).transpose(1, 0, 2).reshape(-1, 16)
        def sample(cells):
            return sum(field[i]*w for i,w in cells)
        for mesh,p,v,cells,fold,turn,motor in self.panels:
            data = sample(cells).reshape((-1, 4, 4))
            strain = ramp(.12, .85, data[:, 0, 3])
            if motor is not None:
                strain[motor] = 0
            mesh.attributes['Strain'].data.foreach_set('value',strain.ravel())
            xyz = p + (data[:, 0, :3]+fold*strain[:,None]) * AXIS * .01
            norm = np.einsum('ij,ijk->ik', v-turn*strain[:,None], data[:, 1:, :3])
            if motor is not None:
                rotation, slide = motor_pose(*sample(self.supports)[:,:3])
                pivot = np.array([129.5,0.,680/15])
                xyz[motor] = (((p[motor]*AXIS*100-pivot) @ rotation.T)+pivot+slide)*AXIS*.01
                norm[motor] = v[motor] @ rotation.T
            length = np.linalg.norm(norm, axis=1)[:, None]
            norm = np.where(length < 1.e-5, v, norm/np.maximum(length, 1.e-5))
            mesh.vertices.foreach_set('co', xyz.ravel())
            mesh.update()
            mesh.normals_split_custom_set_from_vertices(norm * AXIS)
        displacement = sample(self.hub_coords)[:, :3]
        shift = np.clip(displacement * [.77, .67, .14], [-24, -11, -1], [24, 11, 3])
        for obj, anchor, yaw in self.hubs:
            rel = self.orient.transposed() @ (anchor-center)
            corner = (0 if rel.x>0 else 2) + int(rel.y<0)
            obj.location = anchor + self.orient @ point(shift[corner])
            toe = np.clip(displacement[corner,0]*(1 if corner%2 else -1)*.009, -.24, .24)
            obj.rotation_euler.z = yaw-toe


def settle(roads, car, center, orient, probe_height=.45):
    """Под стартом есть запас на появление машины. Для статичной позы ждём опору всех колёс."""
    bpy.context.view_layer.update()
    contacts = []
    for wheel in car["wheels"]:
        local = point(wheel["position"])
        probe = center + orient @ Vector((local.x, local.y, probe_height))
        heights = []
        for road in roads:
            if not road:
                continue
            hit, loc, normal, _ = road.ray_cast(probe-road.location, (0, 0, -1), distance=2*probe_height)
            if hit and abs(normal.z)>.6:
                heights.append(loc.z+road.location.z)
        if not heights:
            raise ValueError('Под стартовой позицией колеса нет дорожной сетки')
        contacts.append([local.x,local.y,1,max(heights)])
    samples = np.asarray(contacts)
    a, b, z = np.linalg.lstsq(samples[:,:3], samples[:,3], rcond=None)[0]
    error = abs(samples[:,:3] @ (a,b,z)-samples[:,3]).max()
    print(f"Кузов на дороге: высота {z:.4f} м, отклонение ступиц от опоры {error*1000:.2f} мм")
    center.z = z
    return orient @ Matrix.Rotation(-math.atan(a),3,'Y') @ Matrix.Rotation(math.atan(b),3,'X')


def main(args):
    if not bpy.app.background:
        raise RuntimeError("Запускайте Blender в фоновом режиме с -b")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    if args.weather and args.scene != "city":
        raise ValueError("--weather работает только с city")
    if args.weather:
        # Blender -P не всегда добавляет каталог сценария в путь поиска.
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            import weather_preview
            import traffic_preview
        finally:
            sys.path.pop(0)
        weather = weather_preview.read_profile(args.weather)
    world = json.loads((args.source / "runtime" / "world.json").read_text(encoding="utf-8"))
    surface.impact = bool(args.impact)
    surface.wet = weather["wet"] if args.weather else 0.
    if args.flora and args.scene != "city":
        raise ValueError("--flora работает только с city")
    meshes = Reader(args.source)
    city = args.scene == "city"
    if args.traffic:
        if not args.weather:
            raise ValueError("Для --traffic нужны city и --weather")
        record = json.loads(args.traffic.read_text(encoding="utf-8"))
        run = record["runs"][args.start]
        frame = run["frames"][round(args.at*20)]
        x, y, angle = run["player"]
        z = world["starts"][args.start]["position"][2] if args.start < len(world["starts"]) else -393
        start = dict(position=[x*100,y*100,z],yaw=math.degrees(angle))
    else:
        start = world["starts"][args.start] if city else dict(position=world["garageCar"], yaw=world["garageYaw"])
    center, yaw = point(start["position"]), -math.radians(start["yaw"])
    orient = Matrix.Rotation(yaw, 3, 'Z')
    roads, lamps = [], []
    if city:
        # Только видимые окрестности. Один прототип зелени на все экземпляры.
        for tile in world["tiles"]:
            at = point(tile["center"])
            if args.weather:
                lamps.extend(point(p) for p in tile["lights"])
            if max(abs(at[i] - center[i]) for i in (0, 1)) > 130 + args.radius:
                continue
            roads.append(meshes.place(tile["mesh"], at))
            meshes.place(tile["deco"], at)
            for field in tile["foliage"]:
                for x, y, z, a, scale in field["instances"]:
                    loc = point((x, y, z))
                    if (loc-center).length <= args.radius:
                        meshes.place(field["mesh"], loc, -math.radians(a), scale)
        if args.flora:
            ground_preview.place(args.flora, world["meadow"], meshes)
    else:
        meshes.place(world["garage"], (0, 0, 0))
    car = world["vehicles"][0]
    if args.ride and (not args.trace or args.impact or not (args.parts or args.stickers)):
        raise ValueError("--ride требует --trace и --parts без --impact")
    if args.bonnet and (not args.trace or args.impact or args.ride or not args.parts):
        raise ValueError("--bonnet требует --trace и --parts без --impact и --ride")
    hood = Bonnet() if args.bonnet else None
    ride = Suspension() if args.ride else None
    if (ride or args.weather) and city:
        orient = settle(roads, car, center, orient)
    if args.weather:
        scenery = set(scene.objects)
    if args.parts or args.stickers or args.weather:
        # В собранной машине стекло фары объединено с другими деталями. Для
        # динамического свечения берём штатные модули той же комплектации.
        spec = args.parts or "color=0"
        if args.weather and args.tuned and not (args.parts or args.stickers):
            spec = ",".join(f"{k}={v}" for k,v in car["tuning"][0]["parts"].items())
        customise(meshes, car, center, orient, yaw, spec, args.stickers, ride, hood)
    else:
        meshes.place(car["tuning"][0]["body"] if args.tuned else car["body"], center, yaw)
        for wheel in car["wheels"]:
            meshes.place(wheel["model"], center + orient @ point(wheel["position"]), yaw)
    collision = None
    if args.impact:
        if not args.parts and not args.stickers:
            raise ValueError("--impact требует сборки из --parts, например color=0")
        collision = Collision(args.impact, meshes, car, orient)
        if not args.trace:
            collision.apply(args.frame, center)
    if args.weather:
        for obj in scene.objects:
            if obj not in scenery:
                obj.rotation_euler = orient.to_euler()
        lights = weather_preview.setup(scene, weather, meshes, center, orient, lamps, op, car["custom"].get("optics", {}))
        if args.traffic:
            traffic_preview.place(record, frame, world, center, meshes, roads, point, settle, weather, lights, args.radius)
    else:
        lighting(scene, city, center, orient)
    if args.hero:
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            import hero_preview
        finally:
            sys.path.pop(0)
        hero_preview.place(args.source, args.hero, center, orient, args.actor, op)
    cam = op("Камера", bpy.data.cameras.new("Камера"))
    scene.camera = cam
    eye = args.eye or ((-7.36, 2.44, 2.28) if city else (4.6, 4.58, 1.21))
    target = args.target or ((1.69, .02, .74) if city else (.1, .0, .80))
    cam.location = center + orient @ Vector(eye)
    cam.rotation_euler = (center + orient @ Vector(target) - cam.location).to_track_quat('-Z', 'Y').to_euler()
    cam.data.lens = args.lens or (39 if city else 42)
    if args.aperture:
        cam.data.dof.use_dof = True
        cam.data.dof.focus_distance = (Vector(eye)-Vector(target)).length
        cam.data.dof.aperture_fstop = args.aperture
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.render.threads_mode, scene.render.threads = 'FIXED', args.threads if args.weather else 2
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 3
    scene.cycles.diffuse_bounces = 1
    scene.cycles.glossy_bounces = 2
    scene.cycles.transparent_max_bounces = 12
    scene.cycles.use_denoising = args.denoise
    scene.cycles.sample_clamp_indirect = 3
    scene.view_settings.view_transform = 'AgX'
    if args.weather:
        scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.render.resolution_x, scene.render.resolution_y = args.width, round(args.width * 9 / 16)
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.filepath = str(args.output.resolve())
    print(f"P35M {args.scene} meshes={len(meshes.meshes)} materials={len(meshes.materials)} objects={len(scene.objects)}")
    if not args.trace:
        bpy.ops.render.render(write_still=True)
        return
    # На входе траектория, полученная в Tests/Orbit.cpp --timed. На выходе отдельные кадры.
    scene.render.use_persistent_data = True
    scene.render.threads = args.threads
    for i, line in enumerate(args.trace.read_text().splitlines()):
        _, x, y, z, a, b, c, fov, *extra = map(float, line.split())
        if hood:
            if len(extra) not in (1,3) or not 0<=extra[0]<=64:
                raise ValueError("В строке --bonnet после угла 0…64° допустимы уровни наддува и фильтра")
            levels = hood.installed
            if len(extra) == 3:
                levels = dict(zip(("boost","air"), extra[1:]))
                for key, level in levels.items():
                    if not level.is_integer() or not 0<=level<len(hood.modules.get(key, ())):
                        raise ValueError(f"Нет модели {key} уровня {level}")
            hood.apply(extra[0],center,orient)
            hood.select(extra[0],levels)
        if ride:
            ride.apply(extra, center, orient)
        if collision:
            collision.apply(int(extra[0]) if extra else args.frame+i, center)
        cam.location = center + orient @ point((x, y, z))
        target = center + orient @ point((a, b, c))
        cam.rotation_euler = (target - cam.location).to_track_quat('-Z','Y').to_euler()
        cam.data.angle = math.radians(fov)
        scene.render.filepath = str(args.output.resolve() / f"{i:04d}.png")
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("scene", choices=("city", "garage"))
    parser.add_argument("output", type=Path)
    parser.add_argument("--source", type=Path, default=DEFAULT)
    parser.add_argument("--width", type=int, default=1280)
    parser.add_argument("--samples", type=int, default=20)
    parser.add_argument("--start", type=int, default=0)
    parser.add_argument("--radius", type=float, default=270)
    parser.add_argument("--weather", type=Path, help="Профиль Tests/Weather.cpp в JSON, только для city")
    parser.add_argument("--flora", type=Path, help="Наземный покров из Tests/Flora.cpp --json")
    parser.add_argument("--traffic", type=Path, help="Трассировка Tests/Traffic.cpp, старты 0…4 или 5 у светофора")
    parser.add_argument("--at", type=float, default=0., help="Секунды в записи трафика")
    parser.add_argument("--lens", type=float)
    parser.add_argument("--hero", type=Path, help="Поза из Tests/Hero.cpp")
    parser.add_argument("--actor", type=float, nargs=4, default=(.14,1.55,0.,0.), help="Вперёд, влево, вверх (м), угол в градусах")
    parser.add_argument("--aperture", type=float, help="Диафрагма, фокус в --target")
    parser.add_argument("--eye", type=float, nargs=3)
    parser.add_argument("--target", type=float, nargs=3)
    parser.add_argument("--trace", type=Path)
    parser.add_argument("--bonnet", action="store_true", help="Осмотр двигателя с открывающимся капотом")
    parser.add_argument("--ride", action="store_true", help="Траектория с расчётом подвески из Tests/Ride.cpp")
    parser.add_argument("--impact", type=Path, help="Поле кузова из Tests/BodyField.cpp --bake")
    parser.add_argument("--frame", type=int, default=0, help="Первый кадр повреждения")
    parser.add_argument("--stickers", type=Path, help="Атлас TGA из Tests/Ink.cpp --render")
    parser.add_argument("--threads", type=int, default=2)
    parser.add_argument("--denoise", action='store_true')
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--tuned", action='store_true')
    choice.add_argument("--parts", help="Например, kit=1,rims=3,rims.rear=2,rimFace=5,rimSize.front=1,color=1,"
                        "wrap=9,wrap.right=1,wrap.left=10,wrap.front=4,wrap.back=0,wrap.top=8,wrapOpacity=70")
    main(parser.parse_args(sys.argv[sys.argv.index("--")+1:]))
