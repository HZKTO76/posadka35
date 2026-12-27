"""Позы Tests/Hero.cpp. Геометрию и нормали считаем в том же C++, что и в UE."""
import struct
import math

import bpy
import numpy as np
from mathutils import Matrix, Vector

LAYERS = ("Body", "Face", "Lashes", "Eye", "Hair", "Teeth", "Glasses")
VERTEX = np.dtype([("bind", "<10f4"), ("uv", "<2f4"), ("rgba", "4u1"), ("links", "8u1")])
AXIS = np.array([1, -1, 1], dtype=np.float32)


def material(source, name):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    bsdf = nodes.get("Principled BSDF")
    tint = nodes.new("ShaderNodeVertexColor")
    tint.layer_name = "Tint"

    def image(suffix):
        tex = nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(str(source / "hero" / (name.lower()+suffix+".png")))
        if suffix:
            tex.image.colorspace_settings.name = "Non-Color"
        return tex.outputs["Color"]

    if name in ("Body", "Face"):
        color = image("")
        normal = nodes.new("ShaderNodeNormalMap")
        normal.inputs["Strength"].default_value = 1.15 if name == "Face" else 1
        link(image("_n"), normal.inputs["Color"])
        link(normal.outputs[0], bsdf.inputs["Normal"])
        channels = nodes.new("ShaderNodeSeparateColor")
        if name == "Face":
            ao = nodes.new("ShaderNodeMixRGB")
            ao.blend_type = "MULTIPLY"
            ao.inputs[0].default_value = 1.
            link(color, ao.inputs[1])
            link(tint.outputs[0], ao.inputs[2])
            color = ao.outputs[0]
            link(image("_r"), channels.inputs[0])
            add = nodes.new("ShaderNodeMath")
            add.operation = "ADD"
            add.inputs[1].default_value = .07
            link(channels.outputs[0], add.inputs[0])
            rough = add.outputs[0]
            reflect = nodes.new("ShaderNodeMath")
            reflect.operation = "MULTIPLY"
            reflect.inputs[1].default_value = .41
            link(channels.outputs[1], reflect.inputs[0])
            scalp = nodes.new("ShaderNodeMath")
            scalp.operation = "MULTIPLY"
            link(reflect.outputs[0], scalp.inputs[0])
            link(tint.outputs[1], scalp.inputs[1])
            link(scalp.outputs[0], bsdf.inputs["Specular IOR Level"])
            bsdf.inputs["Subsurface Weight"].default_value = .15
            bsdf.inputs["Subsurface Scale"].default_value = .0018
        else:
            link(tint.outputs[0], channels.inputs[0])
            rough = channels.outputs[0]
    else:
        color, rough = tint.outputs[0], tint.outputs[1]
        if name in ("Hair", "Lashes"):
            bsdf.inputs["Specular IOR Level"].default_value = .17
    link(rough, bsdf.inputs["Roughness"])
    link(color, bsdf.inputs["Base Color"])
    return mat


def place(source, pose, center, rotation, offset, op):
    with (source / 'runtime/hero.rig').open('rb') as rig, pose.open('rb') as p:
        mode = p.read(4)
        if mode not in (b'CAR1', b'WALK') or struct.unpack('<4sII', rig.read(12)) != (b'P35H', 2, len(LAYERS)):
            raise ValueError('Версия файлов Царёва')
        rig.seek(24, 1)  # центры глаз уже учтены в позе C++
        seated = mode == b'CAR1'
        x, y, z, angle = (-.24, .36, .245, 0) if seated else offset
        pivot = center + rotation @ Vector((x, y, z))
        orient = rotation @ Matrix.Rotation(math.radians(angle), 3, 'Z')
        for name in LAYERS:
            nv, ni, keys = struct.unpack('<III', rig.read(12))
            v = np.fromfile(rig, VERTEX, nv)
            ix = np.fromfile(rig, '<i4', ni)
            rig.seek(keys*28, 1)
            vertices = np.fromfile(p, '<f4', nv*6).reshape(nv, 6)
            if name == 'Glasses' and not seated:
                continue
            mesh = bpy.data.meshes.new(name)
            mesh.materials.append(material(source, name))
            mesh.vertices.add(nv)
            mesh.vertices.foreach_set('co', (vertices[:, :3]*AXIS*.01).ravel())
            mesh.loops.add(ni)
            mesh.loops.foreach_set('vertex_index', ix)
            mesh.polygons.add(ni//3)
            mesh.polygons.foreach_set('loop_start', np.arange(0, ni, 3, dtype=np.int32))
            mesh.polygons.foreach_set('use_smooth', np.ones(ni//3, dtype=bool))
            mesh.update()
            v["uv"][:, 1] = 1-v["uv"][:, 1]
            mesh.uv_layers.new(name='UV0').data.foreach_set('uv', v["uv"][ix].ravel())
            color = mesh.color_attributes.new("Tint", "FLOAT_COLOR", "POINT")
            color.data.foreach_set("color", (v["rgba"].astype(np.float32)/255).ravel())
            mesh.normals_split_custom_set_from_vertices(vertices[:, 3:]*AXIS)
            obj = op(name, mesh)
            obj.location, obj.rotation_euler = pivot, orient.to_euler()
        if p.read(1) or rig.read(1):
            raise ValueError('Неверная длина позы или сетки')
