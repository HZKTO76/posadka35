"""Read-only stream and rail crossing survey after the StreamFit export.
python3 -B Tests/StreamPlants.py --out Saved/StreamFit --end Saved/NorthEnd
Metres. © OpenStreetMap contributors, ODbL 1.0.
"""
import json
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import DATA,check,parts,write
from SpruceCollar import contacts,mix
from SpruceSoil import configure,files
from TreeRoofs import geometry,matrix
from WalkRoots import runtime

MEADOW=r"""
#include "PosadkaFlora.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <set>
int main(int argc,char** argv)
{
    if(argc!=2) return 1;
    std::ifstream input(argv[1],std::ios::binary|std::ios::ate);
    const std::streamoff bytes=input.tellg();
    if(bytes<=0) return 2;
    std::vector<std::uint8_t> data(static_cast<std::size_t>(bytes));
    input.seekg(0);
    PosadkaFlora::Field field;
    if(!input.read(reinterpret_cast<char*>(data.data()),bytes)||!field.Load(data.data(),data.size())) return 3;
    double x,y;
    std::set<int> ids;
    while(std::cin>>x>>y)
    {
        const int i=int(std::floor(x/16)), j=int(std::floor(y/16));
        for(int a=i-2;a<=i+2;++a)
            for(int b=j-2;b<=j+2;++b)
            {
                const int k=field.Find(a,b);
                if(k>=0) ids.insert(k);
            }
    }
    std::cout<<std::setprecision(17);
    for(int id:ids)
        for(const auto& p:field.Emit(id))
            std::cout<<p.X<<' '<<p.Y<<' '<<p.Z<<' '<<p.Yaw<<' '<<p.Width<<' '<<p.Height<<' '<<p.Type<<'\n';
    return std::cin.eof()&&std::cout ? 0:4;
}
"""


def meadow(folder,xy):
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        exe=Path(tmp)/'StreamPlants.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-ISource/Posadka35','-x','c++','-','-o',exe],input=MEADOW,text=True,check=True)
        text=''.join(f'{x} {y}\n' for x,y in xy)
        dump=subprocess.check_output([exe,DATA/'runtime/flora.bin'],input=text,text=True)
    return np.fromstring(dump,sep=' ').reshape(-1,7)


class Surface:
    def __init__(self,triangles):
        self.t=triangles
        self.lo,self.hi=triangles[:,:,:2].min(1),triangles[:,:,:2].max(1)
        self.tree=cKDTree((self.lo+self.hi)*.5)
        self.radius=(self.hi-self.lo).max()*.5+.0001

    def height(self,xy):
        candidates=self.tree.query_ball_point(xy,self.radius,p=np.inf)
        out=np.full(len(xy),-np.inf)
        i=np.repeat(np.arange(len(xy)),list(map(len,candidates)))
        j=np.hstack(candidates).astype(int)
        use=((self.lo[j]<=xy[i])&(xy[i]<=self.hi[j])).all(1)
        i,j=i[use],j[use]
        a,b,c=self.t[j].transpose(1,0,2)
        ex,ey,ez=(b-a).T
        fx,fy,fz=(c-a).T
        dx,dy=(xy[i]-a[:,:2]).T
        det=ex*fy-ey*fx
        det=np.where(abs(det)>1.e-12,det,np.nan)
        u,v=(dx*fy-dy*fx)/det,(dy*ex-dx*ey)/det
        inside=(u>=-1.e-9)&(v>=-1.e-9)&(u+v<=1.+1.e-9)
        np.maximum.at(out,i[inside],(a[:,2]+u*ez+v*fz)[inside])
        return out


def main():
    opt=configure()
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    scene=list(files(opt,world))
    layers={78:[],167:[],75:[]}
    for _,key,path,o in scene:
        if key=='deco':
            path=opt.out/'After'/path.name
            if not path.is_file():continue
        for mi,v,f in parts(path):
            if mi in layers:layers[mi].append(v[f]+o)
    ground,water,ballast=(Surface(np.concatenate(layers[mi])) for mi in (78,167,75))
    axis=np.loadtxt(opt.out/'StreamWidth.csv',delimiter=',',skiprows=1)[:,2:4]
    check(len(axis)==376 and np.linalg.norm(np.diff(axis,axis=0),axis=1).max()<8.1,'unexpected stations')
    route=cKDTree(axis)
    b=meadow(opt.out,axis)
    live,xyz,_=runtime(world,opt)
    groups=[]
    rail=np.array([546.9525,343.3273])
    for kind,points in [('grass',b[:,:3]),('plants',xyz)]:
        nearby=np.linalg.norm(points[:,:2]-rail,axis=1)<23.
        selected=np.where((route.query(points[:,:2])[0]<10.)|nearby)[0]
        xy=points[selected,:2]
        water_z=water.height(xy)
        ground_z=ground.height(xy)
        check(np.isfinite(ground_z[np.isfinite(water_z)]).all(),'missing ground under water')
        on_water=water_z>ground_z
        on_rail=nearby[selected] & np.isfinite(ballast.height(xy))
        print(kind,'probed',len(selected),'wet centres',on_water.sum(),'on MI75 within 23 m',on_rail.sum(),flush=True)
        if kind=='grass':print('grass by type',np.bincount(b[selected[on_water],6].astype(int),minlength=6))
        for j,i in enumerate(selected):
            p=points[i]
            hits=0
            if kind=='plants':
                tile,name,instance,*_=live[i]
                trunk=5<=int(name[7:])<=10
                label='tree' if trunk else 'shrub'
                if trunk:
                    obj=geometry(opt.near,name)[0]@matrix(live[i])+p
                    ids=water.tree.query_ball_point(p[:2],water.radius+np.abs(obj[:,:,:2]-p[:2]).max(),p=np.inf)
                    if ids:
                        a,_,u,_=contacts(obj,water.t[ids])
                        if len(a):
                            on=mix(obj[a],u)
                            hits=(on[:,2]>ground.height(on[:,:2])).sum()
            else:
                label='grass'
                tile,name,instance='',world['meadow'][int(b[i,6])],''
            if hits or on_water[j] or on_rail[j]:
                groups.append([label,tile,name,instance,*np.round(p,6),int(on_water[j]),hits,
                               int(on_rail[j]),round(water_z[j]-ground_z[j],6) if np.isfinite(water_z[j]) else ''])
    for kind in ('tree','shrub','grass'):
        selected=[r for r in groups if r[0]==kind]
        print(kind,'wet centres',sum(r[7] for r in selected),'stems touching',sum(r[8]>0 for r in selected),
              'MI75 crossing',sum(r[9] for r in selected))
    write(opt.out/'StreamPlants.csv','kind tile name instance x_m y_m z_m wet_centre wet_stem_hits rail_23m water_above_m',groups)


if __name__=='__main__':
    main()
