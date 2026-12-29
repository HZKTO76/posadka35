"""Cycles close-up of the real right front wheel on an inspection stand.
Run via Blender's Python or bpy 4.3 after ArchSurface.py --view.
"""
from pathlib import Path
import sys
import bpy
import numpy as np
from mathutils import Vector
from GradeView import unit


def sections(path):
    """The static metal sections retain their authored vertex normals."""
    import struct
    raw = path.read_bytes()
    magic,version,count = struct.unpack_from('<4sII',raw)
    if (magic,version)!=(b'P35M',1):
        raise ValueError(path)
    pos = 12
    for _ in range(count):
        _,nv,ni = struct.unpack_from('<III',raw,pos)
        pos += 12
        v = np.frombuffer(raw,'<f4',nv*9,pos).reshape(-1,9)
        pos += nv*36
        faces = np.frombuffer(raw,'<u4',ni,pos).reshape(-1,3)
        pos += ni*4
        yield v[:,:3],faces,v[:,3:6]


def normal(n,size,rotation):
    v = (n/size) @ rotation
    return v/np.maximum(1.e-9,np.linalg.norm(v,axis=1,keepdims=True))


def finish(name, colour, rough, metal=0., grain=0.):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    connect = mat.node_tree.links.new
    bsdf = nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value = (*colour,1.)
    bsdf.inputs['Roughness'].default_value = rough
    bsdf.inputs['Metallic'].default_value = metal
    if grain:
        noise = nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = grain
        noise.inputs['Detail'].default_value = 2.
        connect(nodes.new('ShaderNodeTexCoord').outputs['Object'],noise.inputs['Vector'])
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Distance'].default_value = .00032
        bump.inputs['Strength'].default_value = .23
        connect(noise.outputs['Fac'],bump.inputs['Height'])
        connect(bump.outputs['Normal'],bsdf.inputs['Normal'])
    return mat


def build(name, xyz, faces, mats, ids=None, normals=None):
    data = bpy.data.meshes.new(name)
    # Reflect UE Y and retain the original P35M triangle order.
    data.from_pydata((xyz*[.01,-.01,.01]).tolist(),[],faces.tolist())
    data.update()
    for mat in mats:
        data.materials.append(mat)
    if ids is not None:
        data.polygons.foreach_set('material_index',ids.astype('i'))
    data.polygons.foreach_set('use_smooth',np.ones(len(faces),dtype=bool))
    if normals is not None:
        data.normals_split_custom_set_from_vertices((normals*[1.,-1.,1.]).tolist())
    obj = bpy.data.objects.new(name,data)
    bpy.context.scene.collection.objects.link(obj)


def draw(view, wheels, brakes, tick, state):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 16
    scene.cycles.seed = 15
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = 920
    scene.render.resolution_y = 742
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Studio')
    scene.world.color = (.12,.14,.17)
    ground = finish('Floor',(.10,.122,.148),.53,0.,180.)
    bpy.ops.mesh.primitive_plane_add(size=20)
    bpy.context.object.data.materials.append(ground)
    cam = bpy.data.cameras.new('FR')
    eye = bpy.data.objects.new('FR',cam)
    scene.collection.objects.link(eye)
    scene.camera = eye
    cam.type = 'ORTHO'
    cam.ortho_scale = .767
    focus = Vector((.01,0.,.276))
    eye.location = focus+Vector((.42,-1.56,.14))
    eye.rotation_euler = (focus-eye.location).to_track_quat('-Z','Y').to_euler()
    for at, power, span, colour in (
            ((.42,.45,1.05),16.,.66,(1.,.88,.73)),
            ((-.76,.23,.56),9.,.63,(.74,.86,1.)),
            ((.44,-.48,.72),28.,.53,(.73,.87,1.)),
            ((.8,.35,.18),5.,.35,(1.,.83,.68))):
        block = bpy.data.lights.new('Strip','AREA')
        block.energy,block.size,block.color = power,span,colour
        lamp = bpy.data.objects.new('Strip',block)
        scene.collection.objects.link(lamp)
        lamp.location = (at[0],-at[1],at[2])
        lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z','Y').to_euler()
    data = np.load(view/f'wheel-{tick}.npz')
    z = unit(data['up'])
    x = unit(np.array([z[2],0.,-z[0]]))
    rotation = np.column_stack((x,np.cross(z,x),z))
    c,s = np.cos(data['spin']),np.sin(data['spin'])
    axle = np.array([[c,0.,s],[0.,1.,0.],[-s,0.,c]]) @ rotation
    origin = np.array([0.,0.,data['height']])
    size = [1.,data['width'],1.]
    steel = finish('Pressed steel',(.285,.305,.306),.36,.83,340.)
    hardware = finish('Fasteners',(.123,.124,.127),.33,.72)
    rotor = finish('Rotor',(.086,.077,.063),.56,.72)
    for i,(v,f,n) in enumerate(sections(wheels/'stock_samara_rim2_r.p35')):
        build('R13', (v*size)@rotation+origin,f,[hardware if i==2 else steel],normals=normal(n,size,rotation))
    for v,f,n in sections(brakes/'torp_brake_1.p35'):
        build('Brake',(v*size)@axle+origin,f,[rotor],normals=normal(n,size,axle))
    rubber = finish('Rubber',(.023,.025,.028),.58,0.,790.)
    lip = finish('Torn edge',(.042,.041,.039),.8)
    cord = finish('Threads',(.27,.21,.16),.69)
    faces = data['faces']
    tag = data['tags'][faces].min(axis=1)
    ids = (tag==251).astype(int)+2*(tag==250)
    build('Samara',data[state]@rotation+origin,faces,[rubber,lip,cord],ids)
    scene.render.filepath = str((view/f'{tick}-{state}.png').resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    view,wheels,brakes = map(Path,sys.argv[1:4])
    for tick in map(int,sys.argv[4:] or [7,17]):
        for state in ('before','after'):
            draw(view,wheels,brakes,tick,state)
