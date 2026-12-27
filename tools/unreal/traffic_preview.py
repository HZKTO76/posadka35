"""Положение машин и биты линз берём из Tests/Traffic.cpp. Сетка и материалы из P35M."""
import math
from mathutils import Matrix, Vector


def place(record, frame, world, center, meshes, roads, point, settle, weather, model, radius):
    gain, spot = model

    def illuminate(obj, i, power):
        slot = obj.material_slots[i]
        mat = slot.material.copy()
        # На общей оптике кузова мог остаться вход воздушной перспективы.
        # У включённой лампы заменяем его собственным цветом из P35M.
        graph = mat.node_tree
        inputs = graph.nodes['Principled BSDF'].inputs
        for plug in ('Emission Strength','Emission Color'):
            for wire in list(inputs[plug].links):
                graph.links.remove(wire)
        tint = next(n for n in graph.nodes if n.type == 'VERTEX_COLOR')
        graph.links.new(tint.outputs['Color'], inputs['Emission Color'])
        inputs['Emission Strength'].default_value = power*gain
        mat.cycles.emission_sampling = 'NONE'
        slot.link, slot.material = 'OBJECT', mat

    for x, y, z, yaw, axis in record["posts"]:
        p = point((x, y, z))
        if (p-center).length > radius:
            continue
        h = -math.radians(yaw)
        orient = Matrix.Rotation(h, 3, 'Z')
        meshes.place('signal_head', p, h)
        for i, (key, power) in enumerate(zip(('red','yellow','green'), (1620,1450,1550))):
            lens = meshes.place('signal_'+key, p + orient @ Vector((.222,0,3.06-.27*i)), h)
            if frame["lights"][axis-1] & (1 << i):
                illuminate(lens, 0, power)

    for data in frame['cars']:
        if not data:
            continue
        x, y, heading, speed, steer, distance, index, brake = data
        car = world['vehicles'][index]
        p = Vector((x, -y, 0))
        if (p-center).length > radius:
            continue
        orient = settle(roads, car, p, Matrix.Rotation(-heading,3,'Z'), probe_height=5.)
        body = meshes.place(car["body"], p)
        body.rotation_euler = orient.to_euler()
        if (p-center).length < 90:
            meshes.place('driver_'+car["type"], p).rotation_euler = orient.to_euler()
        for i, mat in enumerate(body.data.materials):
            if mat == meshes.materials.get(3) and weather['headlights']:
                illuminate(body, i, 840.)
            if mat == meshes.materials.get(4) and (weather['headlights'] or brake):
                illuminate(body, i, 285. if brake else 64.)
        if weather['headlights'] and (p-center).length < 65:
            side, height = [(0,0),(.533,.670),(.423,.562),(.410,.608),(.434,.616),(.443,.656)][index]
            nose = max(b[0] for b in body.bound_box)+.02
            fade = min(1.,(65-(p-center).length)/25.)
            for k in (-1,1):
                spot("Встречная", p+orient @ Vector((nose,k*side,height)), orient @ Vector((1,k*.07,-.054)),
                     750*fade, (1.,.84,.61), 25,11,27,.07,False)
        for w in car['wheels']:
            wheel = meshes.place(w['model'], p+orient @ point(w['position']))
            turn = Matrix.Rotation(-steer if w['front'] else 0,3,'Z')
            wheel.rotation_euler = (orient @ turn @ Matrix.Rotation(distance*100/car['radius'],3,'Y')).to_euler()
        print(f"Поток {car['type']} {speed*3.6:.1f} км/ч, стоп {brake}, дистанция {(p-center).length:.2f} м")
