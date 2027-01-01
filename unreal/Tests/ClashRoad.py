"""№92. Проверка Road::Height и Road::Fit по асфальту P35M 63 на дороге 22.
Из unreal запустить python3 -B Tests/ClashRoad.py Content/PosadkaData Saved/Clash
Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import csv
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from CafeRoute import right, unit
from ShrubSearch import heights
from StationRoad import triangles


def sample(xy, dest):
    # Опрашиваем заголовок игры, чтобы тест не воспроизводил формулу уклона.
    cpp = r"""
#include "PosadkaClashRoad.h"
#include <cstdio>
int main()
{
    namespace R=PosadkaClash::Road;
    std::printf("%.9f %.9f %.9f 0\n",R::X,R::Y,R::Yaw);
    double x,y;
    while (std::scanf("%lf%lf",&x,&y)==2)
    {
        const auto v=R::Fit({x,y,0.,0.});
        std::printf("%.8f %.8f %.8f %.8f\n",R::Height(x,y),v.Z,v.Pitch,v.Roll);
    }
}
"""
    with tempfile.TemporaryDirectory(dir=dest) as folder:
        exe = Path(folder)/'height'
        src = Path(__file__).resolve().parents[1]/'Source/Posadka35'
        subprocess.run([os.getenv('CXX', 'c++'),'-std=c++20','-O2','-Werror','-Wall','-Wextra',
                        '-Wshadow','-pedantic','-I',str(src),'-x','c++','-','-o',str(exe)],
                       input=cpp, text=True, check=True)
        result = subprocess.run([str(exe)],input=''.join(f'{x} {y}\n' for x,y in xy),
                                capture_output=True, text=True, check=True)
    rows = np.fromstring(result.stdout,sep=' ').reshape(-1,4)
    assert len(rows)==len(xy)+1
    return rows[0,:3],rows[1:]


def check(data, dest):
    dest.mkdir(exist_ok=True,parents=True)
    world = json.loads((data/'runtime/world.json').read_text(encoding='utf8'))
    a,b = np.array(world['roads'][22], float)[::-1]*.01
    f = unit(b-a)
    r = right(f)
    centre = a+150.*f
    tiles = [t for t in world['tiles'] if t['mesh'] and
             np.linalg.norm(np.array(t['center'][:2])*.01-centre)<500.]
    floor,_ = triangles(data/'meshes',tiles,np.array([centre-68.,centre+68.]))
    pavement = np.array([t for material,t in floor if material==63])
    local = np.stack(((pavement[:,:,:2]-centre)@f,(pavement[:,:,:2]-centre)@r,
                      pavement[:,:,2]),axis=-1)*100.
    # Два масштаба. У границы выбоины движение колеса отслеживаем через 2 см.
    def grid(xs, ys):
        return np.stack(np.meshgrid(xs,ys),axis=-1).reshape(-1,2)
    fine = grid(np.arange(-1384,-1181,2),np.arange(-308,-105,2))
    xy = np.vstack((grid(np.arange(-6000,2101,10),np.arange(-340,341,10)),fine,
                    [-1283.07,-206.44]))
    anchor,values = sample(xy,dest)
    assert np.max(np.abs(anchor[:2]-100.*centre))<1.e-4
    assert abs(anchor[2]-np.degrees(np.arctan2(f[1],f[0])))<1.e-6
    z,body,pitch,roll = values.T
    actual = heights(local,xy)
    assert np.isfinite(actual).all(),xy[~np.isfinite(actual)][:6]
    err = np.abs(actual-z)
    wheel = np.linalg.norm(xy-[-1283.07,-206.44],axis=1)<=96.
    assert 8.7<body[-1]-actual[-1]<8.8
    assert np.all((pitch>1.2)&(pitch<1.5)) and np.all((roll<-.06)&(roll>-1.35))
    with (dest/'clash-road.csv').open('w',encoding='utf8',newline='') as fp:
        log = csv.writer(fp,lineterminator='\n')
        log.writerow(('area','samples','rms_cm','max_cm','worst_x_cm','worst_y_cm','surface_cm','mesh_cm'))
        for area,mask in [('carriageway',~wheel),('depression',wheel)]:
            i = np.argmax(np.where(mask,err,-1.))
            rms = float(np.sqrt(np.mean(err[mask]**2)))
            print(area,mask.sum(),'RMS cm',round(rms,5),'max cm',round(err[i],5),'at',xy[i])
            log.writerow((area,mask.sum(),*np.round([rms,err[i],*xy[i],z[i],actual[i]],6)))
    assert err[~wheel].max()<.01
    assert err[wheel].max()<.13 and np.sqrt(np.mean(err[wheel]**2))<.06


if __name__=='__main__':
    check(*map(Path,sys.argv[1:3]))
