"""Перевод профиля PosadkaWeather и параметров мокрой дороги в сцену Cycles.
Освещённость приводится к экспозиции одной камеры. Это приближение атмосферы UE.
"""
import json
import math
import bpy
from mathutils import Vector
import numpy as np


def read_profile(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError(f"{path}: ожидается объект с настройками погоды")
    limits = dict(hour=(0, 24), elevation=(-90, 90), azimuth=(0, 360), sunLux=(0, 150000),
                  sky=(0, 4), moonLux=(0, 10), fog=(0, 1), wet=(0, 1), lamps=(0, 1))
    for name, (lo, hi) in limits.items():
        v = data.get(name)
        if type(v) not in (float, int) or not lo <= v <= hi:
            raise ValueError(f"{path}: {name} вне диапазона {lo}…{hi}")
    if type(data.get("headlights")) is not bool:
        raise ValueError(f"{path}: нет флага headlights")
    if type(data.setdefault("brake", False)) is not bool:
        raise ValueError(f"{path}: неверный флаг brake")
    rgb = data.get("sunColor", [])
    if not isinstance(rgb, list) or len(rgb) != 3 or not all(type(c) in (int,float) and 0 <= c <= 1 for c in rgb):
        raise ValueError(f"{path}: неверный sunColor")
    return data


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def ray(azimuth, elevation):
    a, e = map(math.radians, (azimuth, elevation))
    return Vector((math.cos(a)*math.cos(e), -math.sin(a)*math.cos(e), -math.sin(e)))


def clouds(x, y):
    # Поле в плоскости облаков, без разрыва на меридиане или движения при повороте камеры.
    samples = np.random.default_rng(35).random((256, 256), dtype=np.float32)
    result = 0.
    for size, weight in ((1., .47), (2.17, .27), (4.9, .15), (10.8, .074), (23., .036)):
        u, v = x*size, y*size
        i, j = np.floor(u).astype(np.int32), np.floor(v).astype(np.int32)
        a, b = smooth(0, 1, u-i), smooth(0, 1, v-j)
        result += weight*((1-b)*((1-a)*samples[i % 256, j % 256]+a*samples[(i+1) % 256, j % 256])
                        + b*((1-a)*samples[i % 256, (j+1) % 256]+a*samples[(i+1) % 256, (j+1) % 256]))
    return smooth(.51, .71, result)


def sky_map(scene, w, sun, energy):
    # HDR-панорама линейного излучения. В Cycles u = .5 - atan2(y,x)/(2*pi).
    h = 640
    lon = (.5 - (np.arange(2*h, dtype=np.float32)+.5)/(2*h))*math.tau
    lat = ((np.arange(h, dtype=np.float32)[:, None]+.5)/h-.5)*math.pi
    x, y, z = np.cos(lat)*np.cos(lon), np.cos(lat)*np.sin(lon), np.sin(lat)
    facing = np.maximum(0., -x*sun.x-y*sun.y-z*sun.z)
    e = w["elevation"]
    daylight, dusk = smooth(-1., 19., e), smooth(-12., -2., e)
    warm = smooth(-7., .5, e)*(1.-smooth(3., 22., e))
    horizon = np.array([.42, .64, 1.])*dusk + np.array([.17, .29, .64])*(1.-dusk)
    horizon += np.array([.93, .56, .31])*daylight
    top = np.array([.056, .15, .46]) + np.array([.10, .24, .50])*daylight
    mix = (1.-np.exp(-3.8*np.maximum(z, 0.)))[..., None]
    color = (1.-mix)*horizon+mix*top
    coverage = clouds(2.2*x/np.maximum(z, .03), 3.7*y/np.maximum(z, .03))
    coverage *= smooth(.025, .19, z)*(.67+.26*w["wet"])
    haze = np.exp(-np.abs(z)*5.5)*warm*(.45+4.6*facing**6)
    color = color + haze[..., None]*[1., .321, .094]
    lit = np.array([.59, .77, 1.])*(.52+daylight)
    edge = facing**4*(.39 + warm*2.3)*(1.4-coverage)
    cloud = lit + edge[..., None]*w["sunColor"]
    color += (cloud-color)*coverage[..., None]
    glow = (.34*daylight*facing**10 + (1.2*daylight+2.3*warm)*facing**120)
    if e > 0:
        glow += 48.*smooth(.99993, .99999, facing)
    color += (glow*(1.-coverage*.8))[..., None]*w["sunColor"]
    color *= (.085+.915*smooth(-.12, -.003, z))[..., None]
    # Нормируем по облучённости горизонтальной поверхности, вес dΩ cos θ.
    weight = np.maximum(z, 0.)*np.cos(lat)
    gain = energy/(np.sum((color @ [.2126,.7152,.0722])*weight) * (math.pi/h)**2)
    pixels = np.ones((h, 2*h, 4), dtype=np.float32)
    pixels[:, :, :3] = color*gain
    image = bpy.data.images.new('Харовск • небо', width=2*h, height=h, float_buffer=True)
    image.colorspace_settings.name = "Non-Color"
    image.pixels.foreach_set(pixels.ravel())
    scene.world = bpy.data.worlds.new('Небо Харовска')
    scene.world.use_nodes = True
    graph = scene.world.node_tree
    env = graph.nodes.new('ShaderNodeTexEnvironment')
    env.image = image
    graph.links.new(env.outputs[0], graph.nodes['Background'].inputs['Color'])
    return tuple(horizon * gain * .54) + (1.,)


def wet_surface(graph, bsdf, road, w):
    # Метровая шкала и пороги M_Surface. В Blender шум генерирует Noise Texture.
    new, link = graph.nodes.new, graph.links.new

    def feed(socket, value):
        if isinstance(value, bpy.types.NodeSocket):
            link(value, socket)
        else:
            socket.default_value = value

    def calc(name, a, b):
        node = new('ShaderNodeMath')
        node.operation = name
        feed(node.inputs[0], a)
        feed(node.inputs[1], b)
        return node.outputs[0]

    def blend(a, b, t):
        return calc('ADD', a, calc('MULTIPLY', calc('SUBTRACT', b, a), t))

    xy = new('ShaderNodeVectorMath')
    xy.operation = 'MULTIPLY'
    xy.inputs[1].default_value = (1., -1., 0.)
    link(new('ShaderNodeNewGeometry').outputs['Position'], xy.inputs[0])
    gate = float(smooth(.13, .98, w))
    level = -.17*(1.-gate)
    for size, amount in ((4.25, .52), (1.35, .32), (.32, .12), (.071, .04)):
        noise = new('ShaderNodeTexNoise')
        noise.noise_dimensions = '2D'
        noise.inputs['Scale'].default_value = 1./size
        noise.inputs['Detail'].default_value = 0.
        link(xy.outputs[0], noise.inputs['Vector'])
        level = calc('ADD', level, calc('MULTIPLY', amount, noise.outputs[0]))

    def mask(a, b, target):
        node = new('ShaderNodeMapRange')
        node.interpolation_type = 'SMOOTHSTEP'
        link(level, node.inputs['Value'])
        node.inputs['From Min'].default_value = a
        node.inputs['From Max'].default_value = b
        node.inputs['To Max'].default_value = target
        return node.outputs[0]

    dirt = road == 'dirt'
    film = mask(.31, .58, gate)
    pool = mask(.56, .625, gate*(.70 if dirt else 1.))
    scale = new('ShaderNodeVectorMath')
    scale.operation = 'SCALE'
    link(bsdf['Base Color'].links[0].from_socket, scale.inputs[0])
    link(calc('MULTIPLY', blend(1., .55 if dirt else .72, w),
              calc('MULTIPLY', blend(1., .84, film), blend(1., .69, pool))), scale.inputs['Scale'])
    link(scale.outputs[0], bsdf['Base Color'])
    rough = blend(bsdf['Roughness'].default_value, .66 if dirt else .54, w)
    link(blend(blend(rough, .46 if dirt else .305, film), .21 if dirt else .115, pool), bsdf['Roughness'])
    if bsdf['Normal'].is_linked:
        normal = bsdf['Normal'].links[0].from_node
        link(calc('MULTIPLY', 1.-.19*w, calc('MULTIPLY', blend(1., .5, film), blend(1., .06, pool))),
             normal.inputs['Strength'])


def airlight(mat, fog, color):
    # Воздушная перспектива вдоль луча камеры. Без шумного объёма на каждом переотражении.
    graph = mat.node_tree
    new, link = graph.nodes.new, graph.links.new
    bsdf = graph.nodes['Principled BSDF'].inputs
    light = new('ShaderNodeLightPath')
    depth = new('ShaderNodeMath')
    depth.operation = 'MULTIPLY'
    link(light.outputs['Ray Length'], depth.inputs[0])
    depth.inputs[1].default_value = -.16*fog
    trans = new('ShaderNodeMath')
    trans.operation = 'EXPONENT'
    link(depth.outputs[0], trans.inputs[0])
    atten = new('ShaderNodeMixRGB')
    atten.blend_type = 'MULTIPLY'
    link(light.outputs['Is Camera Ray'], atten.inputs[0])
    link(bsdf['Base Color'].links[0].from_socket, atten.inputs[1])
    link(trans.outputs[0], atten.inputs[2])
    link(atten.outputs[0], bsdf['Base Color'])
    haze = new('ShaderNodeMath')
    haze.operation = 'SUBTRACT'
    haze.inputs[0].default_value = 1.
    link(trans.outputs[0], haze.inputs[1])
    primary = new('ShaderNodeMath')
    primary.operation = 'MULTIPLY'
    link(haze.outputs[0], primary.inputs[0])
    link(light.outputs['Is Camera Ray'], primary.inputs[1])
    bsdf['Emission Strength'].default_value = 1.
    link(primary.outputs[0], bsdf['Emission Strength'])
    graph.links.remove(bsdf['Emission Color'].links[0])
    bsdf['Emission Color'].default_value = color
    mat.cycles.emission_sampling = 'NONE'


def street_lights(lamps, center):
    # Первое обновление PosadkaStreet без гистерезиса уже активных светильников.
    candidates = [(math.hypot(p.x-center.x, p.y-center.y), p) for p in lamps]
    nearest = sorted((row for row in candidates if row[0] < 170.), key=lambda row: row[0])[:72]
    outer = max(3., nearest[-1][0]) if len(nearest)==72 else 170.
    for i,(distance,p) in enumerate(nearest):
        yield p, 1.-smooth(.72*outer, outer, distance), i<6 and distance<43.


def setup(scene, w, meshes, center, orient, lamps, op, optics):
    sun = ray(w['azimuth'], w['elevation'])
    lux = w['sunLux']
    diffuse = w['sky']*(4.5+lux*(.005+.032*smooth(-4, 2, w['elevation'])+.184*smooth(2, 25, w['elevation'])))
    direct = lux*float(smooth(0., 2., w['elevation']))
    # Одна адаптация для неба, солнца и ламп. Сохраняется соотношение люкс / люмен.
    gain = 3.1/(diffuse + direct*(.2+.60*max(0., -sun.z)) + 22*w['lamps'] + .5*w['moonLux'] + .01)
    # Имитация автоэкспозиции под открытым небом. Не осветляем сумерки
    # до дневного уровня, оставляем различимыми детали в тени домов.
    height = w['elevation']
    gain *= 1. - .42*smooth(-10., -4., height)*(1.-smooth(-4., 1., height))
    gain *= 1. + .58*smooth(-1., 3., height) + .22*(1.-smooth(-13., -7., height))
    haze = sky_map(scene, w, sun, diffuse*gain)
    # Передние рефлекторы и задние рассеиватели делят материал с кузовом.
    # Создаём независимые экземпляры исключительно в узлах оптики.
    for group, strength in (("head",840.), ("tail",285. if w["brake"] else 64.)):
        original = meshes.materials.get(optics.get(group))
        if original is None or not (w["headlights"] or group=="tail" and w["brake"]):
            continue
        for key, mesh in meshes.meshes.items():
            if not key.startswith("mod_"+group+"light_"):
                continue
            for i,material in enumerate(mesh.materials):
                if material==original:
                    lens = material.copy()
                    lens.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = strength*gain
                    lens.cycles.emission_sampling = 'NONE'
                    mesh.materials[i] = lens

    for mid, material in meshes.materials.items():
        row = meshes.rows[mid]
        if row.get('streetLens') and w['lamps']:
            bsdf = material.node_tree.nodes['Principled BSDF'].inputs
            material.node_tree.links.remove(bsdf['Emission Color'].links[0])
            bsdf['Emission Color'].default_value = (1.,.56,.26,1.)
            bsdf['Emission Strength'].default_value = 850.*w['lamps']*gain
            material.cycles.emission_sampling = 'NONE'
            continue
        if row.get('roadSurface')=='mark':
            bsdf = material.node_tree.nodes['Principled BSDF'].inputs
            pigment = material.node_tree.nodes.new("ShaderNodeVectorMath")
            pigment.operation = 'SCALE'
            pigment.inputs['Scale'].default_value = 4.1*(1.+.72*w['wet'])
            material.node_tree.links.new(bsdf['Base Color'].links[0].from_socket, pigment.inputs[0])
            material.node_tree.links.new(pigment.outputs[0], bsdf['Base Color'])
        if w['wet'] and row.get('roadSurface') in ('road', 'dirt', 'mark'):
            wet_surface(material.node_tree, material.node_tree.nodes['Principled BSDF'].inputs,
                        row['roadSurface'], w['wet'])
        if not row['emission'] and w['fog']:
            airlight(material, w['fog'], haze)

    def distant(name, direction, illuminance, color, angle):
        if illuminance <= 0:
            return
        light = bpy.data.lights.new(name, 'SUN')
        light.energy, light.angle, light.color = illuminance*gain, angle, color
        op(name, light).rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()

    distant('Солнце', sun, direct, w['sunColor'], .012+.010*w['wet'])
    distant('Луна', ray(116, 22), w['moonLux'], (.42,.56,1.), .018)

    def spot(name, loc, direction, intensity, color, outer, inner, reach, size, shadows=True):
        light = bpy.data.lights.new(name, 'SPOT')
        light.spot_size = 2*math.radians(outer)
        light.spot_blend = 1-(1-math.cos(math.radians(inner)))/(1-math.cos(math.radians(outer)))
        light.use_custom_distance, light.cutoff_distance = True, reach
        light.shadow_soft_size, light.use_shadow, light.color = size, shadows, color
        light.energy = gain*intensity*2/(1-math.cos(math.radians((inner+outer)*.5)))
        obj = op(name, light)
        obj.location = loc
        obj.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()

    for side in (-1, 1):
        if w['headlights']:
            loc = center + orient @ Vector((2.16, -side*.61, .59))
            spot('Ближний свет', loc, orient @ ray(side*4, 3.1), 1150, (1.,.84,.61), 25, 11, 65, .07)
        if w['brake']:
            loc = center + orient @ Vector((-2.11, -side*.61, .63))
            spot('Стоп-сигнал', loc, orient @ ray(180.-side*4, 36.), 9, (1.,.018,.013), 31, 13, 2.4, .085, False)

    if w['lamps']:
        for p,fade,shadows in street_lights(lamps, center):
            spot('Фонарь', p-Vector((0,0,.16)), Vector((0,0,-1)), 4650*w['lamps']*fade, (1.,.56,.26),
                 73, 49, 21, .12, shadows)
    print(f"Погода {w['hour']:.2f}ч, высота {w['elevation']:.1f}°, влажность {w['wet']:.2f}, свет {gain:.6g}")
    return gain, spot
