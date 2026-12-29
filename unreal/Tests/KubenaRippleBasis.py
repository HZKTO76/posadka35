"""Проверка касательного базиса и берега до Blender.
Из unreal/ — python3 -B Tests/KubenaRippleBasis.py Saved/RootWater/kubena_73.p35
Метры UE. © участники OpenStreetMap, ODbL 1.0.
"""
import json
from pathlib import Path
import sys

import numpy as np

from NorthPlants import DATA,check
from SpruceSoil import support
from StationSash import read


def main(path):
    ((mi,verts,faces),)=read(path)
    v=np.frombuffer(verts,'<f4').reshape(-1,9).astype(float)
    f=np.frombuffer(faces,'<u4').reshape(-1,3)
    check(mi==167 and f.shape==(274,3),'mesh layout')
    p=v[:,:3]*.01
    uv=v[:,6:8]
    delta=np.abs(np.column_stack((820.-p[:,1],p[:,0]+560.))-uv*[1700.,1100.])
    check(delta.max()<6.e-5,'UV0 precision')
    def basis(positions,uvs):
        tri=positions[f]
        tex=uvs[f]
        diff=tex[:,1:]-tex[:,:1]
        out=np.linalg.inv(diff)@(tri[:,1:]-tri[:,:1])
        return out/np.linalg.norm(out,axis=2,keepdims=True)
    ue=basis(p,uv)
    blender=basis(p*[-1.,1.,1.],uv*[1.,-1.]+[0.,1.])
    check(abs(ue-[[0.,-1.,0.],[1.,0.,0.]]).max()<.0005,'UE tangent')
    check(abs(ue*[-1.,1.,1.]-blender*[[1.],[-1.]]).max()<1.e-9,'inverted V sign')
    print('UV origin maximum error mm',delta.max()*1000.,'max basis drift',
          abs(ue-[[0.,-1.,0.],[1.,0.,0.]]).max())
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    tile=world['tiles'][45]
    scene=[(45,'mesh',DATA/'meshes'/(tile['mesh']+'.p35'),np.array(tile['center'])*.01)]
    probe=np.array([[[-1577.3,226.,0.],[-1577.3,227.41375641,0.]]])
    depth,_=support(scene,probe)
    check(abs(depth[0,0]+1.57793741)<1.e-7 and abs(depth[0,1]+2.)<1.e-7,'MI78 camera')
    print('terrain at Shore and at bank',depth[0])


if __name__=='__main__':
    main(Path(sys.argv[1]))
