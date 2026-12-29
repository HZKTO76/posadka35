"""Matched 2114 wheel poses for LandingActor.py --wheel, on a synthetic 18% slope.

python3 Tests/LandingWheelView.py export <output> <flex> <CordCut> <before.csv> <after.csv>
python3 Tests/LandingWheelView.py render <output> <wheels> <brakes>  (bpy 4.3)
"""
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import sys

import numpy as np

STATES = ('before', 'after')
TICK = 19


def export(out, flex, cutter, before, after):
    from LandingTrace import SOURCE, load
    from TyreDispatch import compile_contact, dispatch
    out.mkdir(parents=True, exist_ok=True)
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(os.getenv('DXC', 'dxc'), SOURCE), 65536)
        for state, file in zip(STATES, (before, after)):
            with file.open() as stream:
                row, = [r for r in csv.DictReader(stream) if int(r['tick']) == TICK]
            r = {k:float(x) for k,x in row.items()}
            if (state == 'before') != (r['tear'] == 0.) or r['air'] != float(state == 'before'):
                raise ValueError(('unexpected reference', r))
            folder = flex
            if r['tear']:
                folder = out/'cut'
                subprocess.run([cutter, flex, folder, row['site'], row['tear'],
                                'stock_samara_tyre_l', '--heel'], check=True)
            v,f = load(folder, 3, -1)
            tags = np.frombuffer((folder/'stock_samara_tyre_l.p35').read_bytes(),
                                 np.uint8, len(v)*36, offset=24)[35::36]
            def fields(*names):
                return [r[k] for k in names]
            up = np.array(fields('ux','uy','uz'))
            ahead = np.array(fields('fx','fy','fz'))
            scale = np.array(fields('scale','width','scale'))
            n = (up-.18*ahead)/np.hypot(1.,.18)
            x = (ahead+.18*up)/np.hypot(1.,.18)
            basis = np.column_stack((x, np.cross(n, x), n))
            if not np.allclose(basis@basis.T, np.eye(3), atol=1.e-6):
                raise ValueError('non-rigid rotation')
            p = v[:,:3]
            if r['tear']:
                plane = fields('c20','c21','c22','c23')
                if not np.allclose(plane, [*(scale*n),r['height']], atol=1.e-5) or not r['weight']:
                    raise ValueError('wheel plane does not match the landing surface')
                cpd = [*fields('drop','tear','site'),-1.,*fields('flange','shift','angle','arc'),
                       *([0.]*12),*plane,r['weight'],0.,1.,r['rebound']]
                p = shader(v, cpd, up)
            world = (p*scale)@basis+[0.,0.,r['height']]
            print(state, 'tick', TICK, 'height cm', r['height'], 'min tread mm', world[f,2].min()*10.)
            np.savez_compressed(out/(state+'.npz'), xyz=world, faces=f, tags=tags, basis=basis,
                                scale=scale, height=r['height'])


def render(out, wheels, brakes, contact=False):
    import bpy
    from mathutils import Vector
    from ArchView import build, finish, normal, sections

    for state in STATES:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = 'CYCLES'
        scene.render.threads_mode = 'FIXED'
        scene.render.threads = 2
        scene.cycles.samples = 20
        scene.cycles.seed = 35
        scene.cycles.use_denoising = True
        scene.cycles.max_bounces = 4
        scene.render.resolution_percentage = 100
        scene.render.resolution_x = 800
        scene.render.resolution_y = 700
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Medium High Contrast'
        scene.world = bpy.data.worlds.new('Studio')
        scene.world.color = (.13,.15,.18)
        bpy.ops.mesh.primitive_plane_add(size=20)
        bpy.context.object.data.materials.append(finish('Ground',(.073,.080,.091),.67,0.,380.))
        camera = bpy.data.cameras.new('Front left')
        eye = bpy.data.objects.new('Front left',camera)
        scene.collection.objects.link(eye)
        scene.camera = eye
        camera.type = 'ORTHO'
        camera.ortho_scale = .748
        focus = Vector((0.,0.,.274))
        eye.location = focus+Vector((-.53,1.72,.215))
        if contact:
            # TreadSeat exports the same loaded mesh with two shader versions.
            camera.ortho_scale = .268
            scene.render.resolution_y = 460
            focus = Vector((-.095, .013, .060))
            eye.location = focus+Vector((-.91,1.60,.215))
        eye.rotation_euler = (focus-eye.location).to_track_quat('-Z','Y').to_euler()
        for at,power,span,rgb in [((.36,.65,1.),24.,.66,(1.,.82,.67)),
                                  ((-.55,.33,.49),12.,.48,(.62,.74,1.)),
                                  ((.65,-.22,.73),29.,.35,(.78,.89,1.)),
                                  ((-.6,-.26,.18),7.,.35,(1.,.83,.61))]:
            light = bpy.data.lights.new('Softbox','AREA')
            light.energy,light.size,light.color = power,span,rgb
            lamp = bpy.data.objects.new('Softbox',light)
            scene.collection.objects.link(lamp)
            lamp.location = at
            lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z','Y').to_euler()
        data = np.load(out/(state+'.npz'))
        origin = np.array([0.,0.,data['height']])
        rot, scale = data['basis'], data['scale']
        metal = finish('Pressed steel',(.29,.305,.32),.34,.82,410.)
        hardware = finish('Fasteners',(.18,.18,.19),.24,.79)
        for i,(v,f,n) in enumerate(sections(wheels/'stock_samara_rim2_l.p35')):
            build('R13',(v*scale)@rot+origin,f,[hardware if i==2 else metal],normals=normal(n,scale,rot))
        for v,f,n in sections(brakes/'torp_brake_0.p35'):
            build('Brake',v*scale+origin,f,[finish('Rotor',(.096,.084,.073),.51,.78)],normals=n)
        tyre = finish('Rubber',(.021,.022,.024),.57,0.,900.)
        lip = finish('Torn edge',(.042,.041,.039),.8)
        cord = finish('Threads',(.27,.21,.16),.69)
        faces = data['faces']
        tag = data['tags'][faces].min(axis=1)
        ids = (tag==251).astype(int)+2*(tag==250)
        build('2114',data['xyz'],faces,[tyre,lip,cord],ids)
        scene.render.filepath = str((out/(state+'.png')).resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    from functools import partial
    {'export':export,'render':render,'contact':partial(render,contact=True)}[sys.argv[1]](*map(Path,sys.argv[2:]))
