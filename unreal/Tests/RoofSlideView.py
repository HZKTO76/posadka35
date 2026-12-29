"""Парное студийное превью Нивы по записи RoofSlide. Запуск из unreal/, Python bpy 4.3.
Входы base.csv new.csv sparks.csv wheels.csv каталог_панелей каталог_колёс
каталог_тормозов выход [--tick 333]. Сетка кузова должна соответствовать шагу.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0,str(Path('../tools/unreal').resolve()))
from preview import Reader, op, point
from garage_materials import laminate
import garage_rims


def sample(path, tick):
    with path.open() as stream:
        return [r for r in csv.DictReader(stream)
                if r['trial']=='asphalt' and r['side']=='-1' and int(r.get('hz',120))==120 and int(r['tick'])==tick]


def world(row, prefix=''):
    x,y,z=(float(row[prefix+k]) for k in 'xyz')
    return Vector((x,-y,z))


def rotation(row):
    x,y,z,w=(float(row['q'+k]) for k in 'xyzw')
    return Quaternion((w,-x,y,-z)).normalized()


def setup(samples, side):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.render.threads_mode='FIXED'
    scene.render.threads=3
    scene.render.resolution_percentage=100
    scene.render.resolution_x=800
    scene.render.resolution_y=480
    scene.render.image_settings.color_mode='RGB'
    scene.cycles.seed=35
    scene.cycles.samples=samples
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=4
    scene.cycles.transparent_max_bounces=12
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Studio')
    scene.world.color=(.12,.15,.20)

    camera=bpy.data.cameras.new('Roof')
    eye=op('Camera',camera)
    scene.camera=eye
    camera.lens=49.
    eye.location=(-3.25,3.75*side,.58)
    focus=Vector((-1.15,.46*side,.33))
    eye.rotation_euler=(focus-eye.location).to_track_quat('-Z','Y').to_euler()
    for loc,power,w,h,tone in (
            ((-1.3,-3.2,3.1),280.,4.6,.65,(.72,.85,1.)),
            ((-3.5,.3,1.25),125.,.7,2.0,(1.,.85,.67)),
            ((.35,1.8,3.8),450.,5.5,1.4,(.72,.88,1.)),
            ((1.5,-1.8,.4),65.,1.4,.3,(.79,.89,1.))):
        light=bpy.data.lights.new('Softbox','AREA')
        light.shape='RECTANGLE'
        light.size,light.size_y,light.energy,light.color=w,h,power,tone
        lamp=op('Strip',light)
        lamp.location=(loc[0],-side*loc[1],loc[2])
        lamp.rotation_euler=(focus-lamp.location).to_track_quat('-Z','Y').to_euler()

    bpy.ops.mesh.primitive_plane_add(size=120)
    asphalt=bpy.data.materials.new('Asphalt')
    bpy.context.object.data.materials.append(asphalt)
    asphalt.use_nodes=True
    nt=asphalt.node_tree
    link,new=nt.links.new,nt.nodes.new
    bs=nt.nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.73
    uv=new('ShaderNodeTexCoord').outputs['Object']
    noise=new('ShaderNodeTexNoise')
    link(uv,noise.inputs['Vector'])
    noise.inputs['Scale'].default_value=112.
    noise.inputs['Detail'].default_value=3.
    noise.inputs['Roughness'].default_value=.68
    ramp=new('ShaderNodeValToRGB')
    a,b=ramp.color_ramp.elements
    a.position=.30
    a.color=(.006,.008,.011,1.)
    b.position=.72
    b.color=(.085,.091,.10,1.)
    link(noise.outputs['Fac'],ramp.inputs['Fac'])
    link(ramp.outputs['Color'],bs.inputs['Base Color'])
    bump=new('ShaderNodeBump')
    bump.inputs['Strength'].default_value=.5
    bump.inputs['Distance'].default_value=.0020
    link(noise.outputs['Fac'],bump.inputs['Height'])
    link(bump.outputs['Normal'],bs.inputs['Normal'])
    return scene


def vehicle(args, panels, row, hubs, yaw, origin):
    reader=Reader(Path('Content/PosadkaData').resolve())
    info=json.loads((panels/'lineup.json').read_text())
    if info['variant']!=17 or not info['niva'] or info['expedition']:
        raise ValueError('Expected stock Niva 21214')
    def linear(c):
        return c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
    for material in reader.rows:
        if material['type']=='Paint':
            material['paintColor']=[linear(((info['rgb']>>k)&255)/255) for k in (16,8,0)]
    center=yaw@(world(row,'body_')-origin)
    def place(path, xyz, pose):
        obj=reader.place(str(path.resolve().with_suffix('')),xyz)
        obj.rotation_mode='QUATERNION'
        obj.rotation_quaternion=yaw@rotation(pose)
        return obj
    low=float("inf")
    for k in range(15):
        obj=place(panels/f'klassik_{k}',center,row)
        xyz=np.empty(3*len(obj.data.vertices),dtype='f')
        obj.data.vertices.foreach_get('co',xyz)
        z=xyz.reshape(-1,3)@np.array(obj.rotation_quaternion.to_matrix()[2])+obj.location.z
        low=min(low,z.min())
    print('Minimum body Z (mm)',low*1000.,flush=True)
    steering=reader.place('saray_steering', center)
    steering.data.transform(Matrix.Translation(point(info['steeringOffset'])))
    steering.rotation_mode='QUATERNION'
    steering.rotation_quaternion=yaw@rotation(row)
    paints=garage_rims.materials(reader,[(0xe2e2d9,-1,-1,-1)]*4,True)
    for hub in hubs:
        idx=int(hub['wheel'])
        side='lr'[idx%2]
        pos=yaw@(world(hub)-origin)
        for j,path in enumerate((args.wheels/f'stock_niva_rim2_{side}',args.wheels/f'stock_steel_tyre_{side}',
                                 args.brakes/f'klassik_brake_{idx}')):
            if j==1 and int(hub['bare']): continue
            obj=place(path,pos,hub if j!=2 else row)
            obj.scale=(info['scale'],info['widthScale'],info['scale'])
            if j!=2: garage_rims.fit(obj,reader,idx//2,paints,j==1)
    if 2 in reader.materials and reader.rows[2]['type']=='Glass':
        laminate(reader.materials[2],reader.rows[2]['opacity'])


def smooth(a,b,t):
    x=max(0.,min(1.,(t-a)/(b-a)))
    return x*x*(3.-2.*x)


def sparks(scene, tracks, yaw, origin):
    # PosadkaSparks.cpp и M_Rain. Маска на трёх сетках, энергия
    # нормирована под Cycles. Непрозрачные поверхности закрывают искры.
    v,f,colors=[],[],[]
    def layer(a,b,cross,start,end,shape,energy,edge=1.):
        m=10
        for i in range(m+1):
            t=i/m
            for j in range(m+1):
                index=len(v)
                u=2.*j/m-1.
                x,y=abs(u),abs(2.*t*edge-1.)
                r=x*x+y*y
                if shape==0:
                    mask=(1.-smooth(.08,1.,x/max(.05,1.-.88*y)))*(1.-smooth(.32,1.,y))
                elif shape==1:
                    mask=max(0.,1.-r)**3
                else:
                    mask=(1.-smooth(.32,1.,r))*(1.-.30*min(1.,r))
                v.append(a.lerp(b,t)+u*cross)
                *rgb,alpha=[p+t*(q-p) for p,q in zip(start,end)]
                colors.append([c*energy*.0019 for c in rgb]+[alpha*mask])
                if i and j: f.append((index-m-2,index-m-1,index,index-1))
    eye=scene.camera.location
    for s in tracks:
        head=yaw@(world(s)-origin)
        vel=yaw@world(s,'v')
        heat,life=float(s['heat']),float(s['life'])
        view=eye-head
        along=vel.normalized()
        side=view.cross(vel).normalized()
        up=side.cross(view).normalized()
        radius=max(.011,view.length*.00265)*(.85+.32*heat)
        length=max(2.*radius,min(.61,vel.length*(.021+.013*heat)+.031))
        alpha=smooth(0.,.09,life)*(.34+.66*heat)*(.94+.06*math.sin(74.*life+8.*int(s['slot'])))
        fringe=(1.,.103,.004,.25*alpha)
        dull=(1.,.067,.002,.04*alpha)
        bright=(1.,.15+.44*heat,.008+.11*heat,alpha)
        tip=(1.,.28+.57*heat,.03+.48*heat,alpha)
        layer(head-along*(.8*length),head+along*(radius*1.5),side*(radius*1.8),fringe,fringe,1,10500.)
        layer(head-along*length,head,side*(radius*.52),dull,bright,0,14600.,.64)
        layer(head-up*(radius*.48),head+up*(radius*.48),side*(radius*.48),tip,tip,2,16000.)
    data=bpy.data.meshes.new('Metal sparks')
    data.from_pydata(v,[],f)
    data.update()
    color=data.color_attributes.new('Energy','FLOAT_COLOR','POINT')
    color.data.foreach_set('color',np.asarray(colors,'f').ravel())
    mat=bpy.data.materials.new('Sparks')
    mat.use_nodes=True
    mat.cycles.emission_sampling='NONE'
    nt=mat.node_tree
    new,link=nt.nodes.new,nt.links.new
    vertex=new('ShaderNodeVertexColor')
    vertex.layer_name='Energy'
    mix=new('ShaderNodeMixShader')
    emission=new('ShaderNodeEmission')
    link(vertex.outputs['Color'],emission.inputs['Color'])
    link(vertex.outputs['Alpha'],mix.inputs[0])
    link(new('ShaderNodeBsdfTransparent').outputs[0],mix.inputs[1])
    link(emission.outputs[0],mix.inputs[2])
    link(mix.outputs[0],nt.nodes.get('Material Output').inputs['Surface'])
    data.materials.append(mat)
    obj=op('Sparks',data)
    obj.visible_shadow=False
    obj.visible_diffuse=False
    return obj


def run(args):
    previous,=sample(args.base,args.tick)
    pose,=sample(args.after,args.tick)
    tracks=sample(args.sparks,args.tick)
    if (int(previous['live']) or len(tracks)!=int(pose['live']) or not tracks or
        any(previous[k]!=pose[k] for k in ('time','trial','tick','hz','side','ground'))):
        raise ValueError('Unmatched telemetry')
    if not args.before_hubs and previous['body_z']!=pose['body_z']:
        raise ValueError('Different heights require --before-hubs for the baseline')
    args.out.mkdir(parents=True,exist_ok=True)
    # Одна система отсчёта и камера для двух версий. В том числе
    # если проверяемая опора подняла кузов относительно прежней точки.
    yaw=Quaternion((0,0,1),float(previous['yaw']))
    origin=world(previous,'body_')
    origin.z=0.
    print('Tick',args.tick,'sparks',len(tracks),flush=True)
    # Вид немного сзади и со стороны следа. Знак выбираем один раз.
    side=1 if sum((yaw@(world(s)-origin)).y for s in tracks)>=0. else -1
    for name in ('before','after'):
        if args.only and args.only!=name:
            continue
        after=name=='after'
        scene=setup(args.samples,side)
        hubs=sample(args.hubs if after else (args.before_hubs or args.hubs),args.tick)
        if sorted(int(h['wheel']) for h in hubs)!=[0,1,2,3]:
            raise ValueError('Missing hubs')
        vehicle(args,(args.after_panels or args.panels) if after else args.panels,
                pose if after else previous,hubs,yaw,origin)
        if after:
            sparks(scene,tracks,yaw,origin)
        scene.render.filepath=str((args.out/(name+'.png')).resolve())
        bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('base','after','sparks','hubs','panels','wheels','brakes','out'):
        cli.add_argument(name,type=Path)
    cli.add_argument('--tick',type=int,default=333)
    cli.add_argument('--samples',type=int,default=20)
    cli.add_argument('--before-hubs',type=Path,help='Иные позы колёс в контрольном заезде')
    cli.add_argument('--after-panels',type=Path,help='Иные деформированные панели после изменения')
    cli.add_argument('--only',choices=['before','after'])
    run(cli.parse_args())
