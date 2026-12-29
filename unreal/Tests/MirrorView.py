"""Нива 21214 в Blender Cycles по измеренной позе кузова и двух зеркал.
Из unreal/ под Python c bpy 4.3. Входы after.csv.gz poses.csv панели_до
двери_и_зеркала_после каталог_вывода [--tick 205]. Боковые двери закрыты.
"""
import argparse
import csv
import gzip
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0,str(Path('Tests').resolve()))
import RoofSlideView as studio


def rows(path,tick):
    opener=gzip.open if path.suffix=='.gz' else open
    with opener(path,'rt') as f:
        return [r for r in csv.DictReader(f) if r['trial']=='asphalt' and r['side']=='-1'
                and int(r.get('hz',120))==120 and int(r['tick'])==tick]


class Panels:
    def __init__(self,src,doors):
        self.src=src
        self.doors=doors

    def __truediv__(self,name):
        if self.doors and name in ('klassik_10','klassik_11'):
            return self.doors/name
        return self.src/name


def attach(state,args,yaw,origin):
    reader=studio.Reader(Path('Content/PosadkaData').resolve())
    for p in state:
        door=int(p['door'])
        name='niva_mirror_l' if door==10 else 'niva_mirror_r'
        # Базис UE (вперёд, вправо, вверх). Ось Y меняет знак в обеих системах.
        transform=Matrix([studio.world(p,'f'),-studio.world(p,'r'),studio.world(p,'u')]).transposed()
        if abs(transform.determinant()-1.)>1.e-5:
            raise ValueError('invalid mirror axes')
        loc=yaw@(studio.world(p)-origin)
        obj=reader.place(str((args.split/name).resolve()),loc)
        obj.rotation_mode='QUATERNION'
        obj.rotation_quaternion=yaw@transform.to_quaternion()
        xyz=np.empty(3*len(obj.data.vertices),'f')
        obj.data.vertices.foreach_get('co',xyz)
        surface=xyz.reshape((-1,3))@np.array(obj.rotation_quaternion.to_matrix()).T+np.array(loc)
        print('Door',door,'Mode',p['mode'],'Angle',p['angle'],'BBox',surface.min(0),surface.max(0),flush=True)


def camera(scene,row,yaw,wide):
    eye=scene.camera
    eye.data.clip_start=.003
    # Левое зеркало цельной двери задаёт неизменную точку отсчёта.
    pos=yaw@studio.rotation(row)@Vector((.45,.894,1.1645))
    pos.z+=float(row['body_z'])
    focus=Vector((pos.x,pos.y,max(.091,pos.z)))
    if wide:
        # Вид сзади для сравнения всей машины и следа за ней.
        focus=Vector((-1.58,.56,.56))
        eye.location=(-3.50,-1.23,.63)
        eye.data.lens=27.
    elif int(row['tick'])<=238:
        eye.location=focus+Vector((-.68,1.22,.025-focus.z))
        eye.data.lens=63.
        if 212<=int(row['tick'])<=220:
            focus.x-=.155
            eye.data.lens=55.
        lamp=bpy.data.lights.new('Fill','AREA')
        lamp.shape='RECTANGLE'
        lamp.size,lamp.size_y,lamp.energy,lamp.color=.93,.21,5.,(.94,.93,.89)
        fill=studio.op('Fill',lamp)
        fill.location=focus+Vector((-.68,1.38,.10-focus.z))
        fill.rotation_euler=(focus-fill.location).to_track_quat('-Z','Y').to_euler()
    else:
        eye.location=focus+Vector((-.93,-1.34,.12))
        eye.data.lens=56.
    eye.rotation_euler=(focus-eye.location).to_track_quat('-Z','Y').to_euler()
    print('Eye',eye.location,'Focus',focus,'Mirror',pos,flush=True)


def run(args):
    body,=rows(args.body,args.tick)
    yaw=Quaternion((0,0,1),float(body['yaw']))
    origin=studio.world(body,'body_')
    origin.z=0.
    hubs=rows(args.hubs,args.tick)
    if len(hubs)!=4: raise ValueError('incomplete wheel poses')
    args.out.mkdir(parents=True,exist_ok=True)
    for name in ('before','after'):
        if args.only and args.only!=name: continue
        scene=studio.setup(args.samples,1)
        camera(scene,body,yaw,args.wide)
        panels=Panels(args.src,args.split if name=='after' else None)
        studio.vehicle(args,panels,body,hubs,yaw,origin)
        if name=='after':
            state=rows(args.poses,args.tick)
            if sorted(int(p['door']) for p in state)!=[10,11]: raise ValueError('incomplete mirror poses')
            attach(state,args,yaw,origin)
        framing='_wide' if args.wide else ''
        scene.render.filepath=str((args.out/f'{args.tick}{framing}_{name}.png').resolve())
        bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for k in ('body','poses','src','split','out'): parser.add_argument(k,type=Path)
    parser.add_argument('--hubs',type=Path)
    parser.add_argument('--wheels',type=Path,default=Path('Saved/Fair/wheels'))
    parser.add_argument('--brakes',type=Path,default=Path('Saved/Fair/brakes'))
    parser.add_argument('--tick',type=int,default=205)
    parser.add_argument('--samples',type=int,default=18)
    parser.add_argument('--wide',action='store_true')
    parser.add_argument('--only',choices=['before','after'])
    args=parser.parse_args()
    if not args.hubs: args.hubs=args.body.with_name('latest.csv.gz')
    run(args)
