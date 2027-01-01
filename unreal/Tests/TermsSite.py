"""№92. P35M, модели и траектории сцены у обочины. Всё в сантиметрах UE.
© Участники OpenStreetMap, ODbL 1.0. Собрать Tests/TermsProps.cpp в Saved/Terms/TermsProps.
Из unreal выполнить python3 -B Tests/TermsSite.py Content/PosadkaData Saved/Terms
"""
import csv
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from CafeRoute import right, unit
from RiverRoute import clear
from ShrubSearch import heights
from StationRoad import triangles
from StationSash import read
from WestRoute import around


def check(data, dest):
    exe = dest/'TermsProps'
    world = json.loads((data/'runtime/world.json').read_text(encoding='utf8'))
    a,b = np.array(world['roads'][22],float)[::-1]*.01
    f = unit(b-a)
    r = right(f)
    centre = a+150.*f
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.linalg.norm(np.array(t['center'][:2])*.01-centre)<500.]
    floor,_ = triangles(data/'meshes',tiles,np.array([centre-34.,centre+34.]))
    mesh = np.array([t for mi,t in floor if mi in (63,78)])
    support = np.stack(((mesh[:,:,:2]-centre)@f,(mesh[:,:,:2]-centre)@r,mesh[:,:,2]),axis=-1)*100.
    xs = np.arange(-1500.,2101.,5.)
    xy = np.stack(np.meshgrid(xs,np.arange(-455.,-408.,2.5)),axis=-1).reshape(-1,2)
    sample = subprocess.run([exe,'--height'],input=''.join(f'{x} {y}\n' for x,y in xy),
                            text=True,capture_output=True,check=True)
    computed = np.fromstring(sample.stdout,sep=' ')
    pavement = heights(support,xy)
    diff = np.abs(computed-pavement)
    assert np.max(diff)<.002
    walk = subprocess.run([exe,'--walk'],capture_output=True,text=True,check=True)
    route = np.fromstring(walk.stdout,sep=' ')
    pos = route[:3]
    yaw,pitch,roll = np.radians(route[3:6])
    players = route[6:].reshape(3,841,3)
    # Точный габарит ДПС с обоими зеркалами. Зазор по Y или позади машины
    # даёт консервативную нижнюю оценку для всего коридора между выборками.
    sy,sp,sr = np.sin([yaw,pitch,roll])
    cy,cp,cr = np.cos([yaw,pitch,roll])
    basis = np.array([[cp*cy,cp*sy,sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp],
                      [-cr*sp*cy-sr*sy,sr*cy-cr*sp*sy,cr*cp]])
    car = np.vstack([np.frombuffer(v,'<f4').reshape(-1,9)[:,:3] for _,v,_ in
                     read(data/'meshes/dps.p35')])@basis+pos
    y0 = car[:,1].min()
    assert y0+411.>130.
    captain = players[2]
    assert captain[:,1].min()+411.>68. and y0-captain[:,1].max()>45.
    paths = [('rail',xy,computed),*[(name,p[:,:2],p[:,2]) for name,p in
                                 zip(('tsarev','utug','captain'),players)]]
    # Проверяем декор и деревья отдельно от триангуляции покрытия.
    query = np.vstack([points[::16] for _,points,_ in paths])
    origin = centre+query[:,:1]*.01*f+query[:,1:]*.01*r
    blocks = []
    for faces,_ in around(data,tiles,origin):
        side = (faces[:,:,:2]-centre)@r
        along = (faces[:,:,:2]-centre)@f
        use = (side.min(1)<=4.) & (side.max(1)>=-5.) & (along.max(1)>=-16.) & (along.min(1)<=22.)
        if use.any():
            blocks.append(faces[use])
    scene = np.concatenate(blocks)
    with (dest/'terms-site.csv').open('w',encoding='utf8',newline='') as fp:
        log = csv.writer(fp,lineterminator='\n')
        log.writerow(('path','samples','max_z_error_cm','x_end_cm','y_end_cm','z_end_cm','rail_margin_cm'))
        for name,points,z in paths:
            err = np.max(np.abs(heights(support,points)-z))
            assert err<.002,(name,err)
            if name=='rail':
                probes = np.stack((xs[::8],np.full_like(xs[::8],-432.)),axis=1)
                box = (.22,.235,.43)
            else:
                probes = points[::6]
                box = (.35,.35,.92)
            for (x,y),height in zip(probes,heights(support,probes)):
                clear(scene,centre+.01*(x*f+y*r),f,.01*height,box)
            margin = '' if name=='rail' else round(points[:,1].min()+411.,3)
            log.writerow((name,len(points),round(err,6),*np.round(points[-1],3),round(z[-1],3),margin))
            print(name,len(points),'max cm',round(err,6))
    print('captain to patrol min cm',round(y0-captain[:,1].max(),3))


if __name__=='__main__':
    check(*map(Path,sys.argv[1:3]))
