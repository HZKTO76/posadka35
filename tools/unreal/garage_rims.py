"""Штатные колёса из FactoryRim и четыре образца эмали для garage_review."""
import json
import re


ZONES = ("rimFace", "rimLip", "rimFace.rear", "rimLip.rear")


def read_mix(path):
    data = json.loads(path.read_text(encoding="utf-8-sig"))
    if not isinstance(data, dict) or data.keys() != set(ZONES):
        raise ValueError(f"{path} — нужны четыре зоны {', '.join(ZONES)}")
    result = []
    for key in ZONES:
        values = data[key]
        if not isinstance(values, list) or len(values) != 4:
            raise ValueError(f"{key} — нужен массив [RGB, металлик, гладкость, лак]")
        tint, *finish = values
        if isinstance(tint, str) and re.fullmatch("[0-9a-fA-F]{6}", tint):
            tint = int(tint, 16)
        if type(tint) is not int or not -1 <= tint <= 0xffffff:
            raise ValueError(f"{key} — недопустимый RGB")
        if not all(type(v) is int for v in finish) or (finish != [-1]*3 and not all(0 <= v <= 100 for v in finish)):
            raise ValueError(f"{key} — нужны три целых процента либо три значения -1")
        result.append((tint, *finish))
    return result


def stock_paths(directory, wheels, steel, compact=False, niva=False, expedition=False, cover="", tyre_cover=""):
    # PosadkaFactory::Part и Diameter. Передняя и задняя оси разделяют сетки.
    prefix, size = ("stock_steel", 2) if steel else ("stock_alloy", 0)
    if cover not in ("", "tico", "lanos", "samara"):
        raise ValueError("Неизвестный заводской диск")
    if tyre_cover and (cover != "samara" or tyre_cover not in ("lanos", "vaz2112")):
        raise ValueError("Неизвестная пара диска и покрышки")
    if compact or cover:
        prefix, size = "stock_m150", 2
    assemblies = []
    for i, wheel in enumerate(wheels):
        if (wheel["front"], wheel["left"]) != (i < 2, i % 2 == 0):
            raise ValueError("Порядок колёс должен совпадать с PosadkaMode::SyncWheels")
        side = "l" if wheel["left"] else "r"
        rim = "stock_" + cover if cover else "stock_niva" if niva else prefix
        if tyre_cover == "vaz2112":
            rim = "stock_vaz2112"
        tyre = "stock_" + tyre_cover if tyre_cover else rim if cover else "stock_niva_trail" if niva and expedition else prefix
        assemblies.append([directory / f"{rim}_rim{size}_{side}.p35", directory / f"{tyre}_tyre_{side}.p35"])
    return assemblies


def smooth(a, b, x):
    t = max(0., min(1., (x-a)/(b-a)))
    return t*t*(3.-2.*t)


def coating(base, mix, steel, lip):
    """APosadkaMode::SyncWheels, PosadkaLacquer::RimParameters и PearlStrength."""
    row = base.copy()
    if steel:
        row.update(rimColor=[23/255]*3, roughness=.10 if lip else .50, metallic=.90 if lip else .30)
    else:
        # После WheelTrim у заводского литья матовые спицы и полированная кромка.
        # MI_14/15 хранят серебристый пигмент, а их R/M относятся к сменным дискам.
        row.update(roughness=.10 if lip else .30, metallic=.95 if lip else .83)
    tint, metal, gloss, coat = mix
    if tint >= 0:
        srgb = (c/255 for c in tint.to_bytes(3, "big"))
        row["rimColor"] = [x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4 for x in srgb]
    # -1 сохраняет параметры экземпляра материала, включая линейный заводской цвет.
    if metal < 0:
        return row, 0.
    m, matte, c = metal/100, 1-gloss/100, coat/100
    rough = .05 + .85*matte
    if steel:
        bare = .056 + .729*matte**(.67 if lip else .48)
        rough += (bare-rough)*smooth(.7, .95, m)*(1-smooth(0., .35, c))
    row.update(roughness=rough, metallic=m, clearCoat=c,
               clearCoatRoughness=.04+.54*smooth(.2, .97, matte))
    pearl = smooth(0., 1., 1-abs(metal-45)/22)*smooth(0., 1., 1-abs(gloss-78)/30)*c
    return row, pearl


def pearl_layer(material, strength):
    """PEARL из make_materials.py. У дисков маска равна единице."""
    graph = material.node_tree
    node, link = graph.nodes.new, graph.links.new

    def calc(operation, *values):
        n = node("ShaderNodeMath")
        n.operation = operation
        for socket, value in zip(n.inputs, values):
            if isinstance(value, (int, float)):
                socket.default_value = value
            else:
                link(value, socket)
        return n.outputs[0]

    bsdf = graph.nodes.get("Principled BSDF").inputs
    base = bsdf["Base Color"].links[0].from_socket
    geo = node("ShaderNodeNewGeometry")
    dot = node("ShaderNodeVectorMath")
    dot.operation = "DOT_PRODUCT"
    link(geo.outputs["Normal"], dot.inputs[0])
    link(geo.outputs["Incoming"], dot.inputs[1])
    nv = calc("MINIMUM", 1., calc("ABSOLUTE", dot.outputs["Value"]))
    inside = calc("SQRT", calc("MULTIPLY_ADD", calc("MULTIPLY", nv, nv), 1/1.52**2, 1-1/1.52**2))
    rgb = node("ShaderNodeSeparateXYZ")
    link(base, rgb.inputs[0])
    r, g, b = rgb.outputs
    peak = calc("MAXIMUM", r, calc("MAXIMUM", g, b))
    gain = calc("MULTIPLY_ADD", peak, .48, .085)
    pearl = node("ShaderNodeCombineXYZ")
    for channel, wavelength in zip(pearl.inputs, (650, 530, 460)):
        phase = calc("MULTIPLY", inside, 6.2831853*2*1.52*394/wavelength)
        band = calc("MULTIPLY_ADD", calc("COSINE", phase), -.5, .5)
        link(calc("MULTIPLY", gain, band), channel)
    mix = node("ShaderNodeMixRGB")
    link(calc("MULTIPLY_ADD", nv, -.23*strength, .4*strength), mix.inputs[0])
    link(base, mix.inputs[1])
    link(pearl.outputs[0], mix.inputs[2])
    link(mix.outputs[0], bsdf["Base Color"])


def materials(reader, mixes, steel):
    from preview import surface
    result = []
    for i, mix in enumerate(mixes):
        mid = 14+i%2
        base = reader.rows[mid]
        if base["type"] != ("RimLip" if i%2 else "RimFace"):
            raise ValueError(f"Изменился материал MI_{mid}")
        row, pearl = coating(base, mix, steel, i%2)
        mat = surface(mid, row, reader.root)
        mat.name = ZONES[i]
        if pearl > 0:
            pearl_layer(mat, pearl)
        result.append(mat)
    return result


def fit(obj, reader, axle, paints, tyre):
    # Подмена материала на объекте, иначе передняя ось перекрасит заднюю.
    expected = (1,) if tyre else (14, 15, 1)
    if tuple(obj.data.materials) != tuple(reader.materials.get(i) for i in expected):
        raise ValueError(f"{obj.name} — неверные секции FactoryRim, ожидаются {expected}")
    if not tyre:
        for i in range(2):
            slot = obj.material_slots[i]
            slot.link = "OBJECT"
            slot.material = paints[2*axle+i]
