"""Автономный профиль остатка Молодёжной, варианты 151 и 229.
Из unreal/ после Tests/check_north.py и двух экспортов Porches.
python3 -B Tests/NorthContinuation.py Saved/North/NorthPlants Saved/Porches/g++-out/After Saved/North/After Saved/North/Continuation --after Saved/North/Canopy/After.txt --paths Saved/North/Lanes/Paths.csv
Каждая из трёх строк --after содержит имя модели, индекс экземпляра в
detail_96 и координаты в сантиметрах, разделители — пробелы.
Например, nature_9 96 -156876.963 -126926.830 120.589
План и геометрия из проекта © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import math
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree

from CityLinks import interval
from MolodezhnayaClearance import clip
from NorthPlants import DATA, alignment, catalog, check, model, parts, write


def sources(world,porches,north):
    files={}
    for tile in world['tiles']:
        for key in ('mesh','deco'):
            name=tile[key]
            if not name:
                continue
            filename=name+'.p35'
            path=next(p/filename for p in (north,porches,DATA/'meshes') if (p/filename).is_file())
            if name in ('city_95','detail_95','city_96','detail_96'):
                check(path.parent==(north if name.endswith('96') else porches),'wrong export '+name)
            files[name]=(key,path,np.array(tile['center'])*.01)
    return files


def lane_ends():
    with (DATA/'runtime/traffic.bin').open('rb') as stream:
        check(struct.unpack('<4sII',stream.read(12))==(b'P35T',1,10),'traffic.bin')
        for i in range(10):
            n,loop=struct.unpack('<II',stream.read(8))
            line=np.array(list(struct.iter_unpack('<ff12x',stream.read(20*n))))
            if i in (6,7):
                check(not loop,'open roads')
                yield i,line[0 if i==6 else -1]


def segments(world):
    a=np.array(world['roads'][151][-3:])*.01
    b=np.array(world['roads'][229])*.01
    length=math.dist(a[1],a[2])
    # From both lane ends plus more than 2.34 m for the trailing bumper.
    direction=(a[1]-a[0])/math.dist(a[1],a[0])
    for i,end in lane_ends():
        delta=end-a[1]
        station=delta@direction-length
        offset=delta@np.array([-direction[1],direction[0]])
        check(abs(station+42.)<.04 and abs(offset-1.625*(1 if i==7 else -1))<.001,
              'traffic end moved')
        print('traffic',i,'relative to 205',round(station,5),'m, right',round(offset,5),'m')
    a[0]=a[1]-direction*(45.-length)
    for road,axis,offset in ((151,a,-45.),(229,b,0.)):
        for k,(p,q) in enumerate(zip(axis,axis[1:])):
            length=math.dist(p,q)
            yield road,k,p,q,offset,length
            offset+=length


def near(world,exe,files,lines):
    # Filter by asset bounding box before inspecting triangles. Other tiles
    # may overlap, so check the placement bounds of all sources.
    points=np.concatenate([np.linspace(a,b,math.ceil(length/.05)+1) for _,_,a,b,_,length in lines])
    axis=cKDTree(points)
    low,high=points.min(0)-10.,points.max(0)+10.
    for name,(kind,file,origin) in files.items():
        for mat,v,f in parts(file):
            if not len(f):
                continue
            xy=v[:,:2]+origin[:2]
            if (xy.max(0)<low).any() or (xy.min(0)>high).any():
                continue
            yield kind,name,mat,v+origin,f
    objects=list(catalog(world))
    _,removed=alignment(exe,objects)
    check(removed.sum()==8,'review North foliage')
    distance=axis.query(np.array([o[4:6] for o in objects])*.01)[0]
    radius=np.array([model(o[1])[0]*o[-1] for o in objects])
    trunk=np.array([o[3] for o in objects])
    minimum=np.min((distance-.22*np.array([o[-1] for o in objects]))[trunk&~removed])
    print('lower bound to retained trunk from 5.5 m strip',round(minimum-.025-2.75,4),'m')
    check(minimum>2.78,'trunk collision')
    for idx in np.flatnonzero((distance<radius+10.03)&~removed):
        tile,mesh,instance,solid,x,y,z,yaw,scale=objects[idx]
        c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        rot=scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        name=f'{tile}/{mesh}/{instance}'
        for mat,v,f in model(mesh)[1]:
            yield 'plant',name,mat,v@rot+np.array([x,y,z])*.01,f


def pavement(groups):
    tri=np.concatenate([p[f] for kind,_,mat,p,f in groups if kind=='mesh' and mat==63])
    lo,hi=tri[:,:,:2].min(1),tri[:,:,:2].max(1)
    return tri,lo,hi


def obstruction(tris,length):
    # Project all triangles into a section volume. Clip each triangle on all
    # 6 planes, including vertical faces, overhead beams and sparse boards.
    low=np.array([0.,-10.,-.3])
    high=np.array([length,10.,3.6])
    ids=np.flatnonzero(((tris.min(1)<=high)&(tris.max(1)>=low)).all(1))
    best=1000.
    count=0
    point=None
    for i in ids:
        p=tris[i].tolist()
        for k,(a,b) in enumerate(zip(low,high)):
            p=clip(p,k,a,b)
        if not p:
            continue
        left=min(q[1] for q in p)
        right=max(q[1] for q in p)
        nearest=max(0.,left,-right)
        if nearest<=2.75:
            count+=1
        if nearest<best:
            best=nearest
            point=min(p,key=lambda q:abs(q[1]))
    return count,best,point


def obstacles(groups,lines,out):
    rows=[]
    for road,seg,a,b,start,length in lines:
        u=(b-a)/length
        right=np.array([-u[1],u[0]])
        frame=np.stack((u,right),axis=1)
        for kind,name,mat,p,f in groups:
            if (kind=='mesh' and mat in (63,75,78)) or (name=='detail_95' and mat==96):
                continue
            q=p.copy()
            q[:,:2]=(p[:,:2]-a)@frame
            if (q[:,:2].max(0)<[0.,-10.]).any() or (q[:,:2].min(0)>[length,10.]).any():
                continue
            hits,dist,at=obstruction(q[f],length)
            if at is None:
                continue
            rows.append([road,seg,kind,name,mat,hits,round(start+at[0],5),round(at[1],5),
                         round(at[2],5),round(dist-2.75,5)])
    write(out/'Objects.csv','road segment layer id material hits s_m right_m z_m margin_m',rows)
    for road in (151,229):
        for layer in ('mesh','deco','plant'):
            local=[r for r in rows if r[0]==road and r[2]==layer]
            print(road,layer,'nearest',min(local,key=lambda r:r[-1],default='beyond 10 m'))
    conflicts={r[3] for r in rows if r[5]>0 and r[2]=='plant' and r[4]==62}
    check(conflicts=={'detail_96/nature_9/96','detail_96/nature_10/65','detail_96/nature_10/66'}
          and all(r[5]==0 or (r[2]=='plant' and r[4]==62) for r in rows),'unexpected obstruction')


def cross_sections(mesh,lines,out):
    tri,_,_=mesh
    rows=[]
    for road,seg,a,b,start,length in lines:
        u=(b-a)/length
        right=np.array([-u[1],u[0]])
        xy=(tri[:,:,:2]-a)@np.stack((u,right),axis=1)
        keep=((xy.max(1)>=[0.,-8.])&(xy.min(1)<=[length,8.])).all(1)
        q=tri[keep].copy()
        q[:,:,:2]=xy[keep]
        f=q.tolist()
        minimum,maximum=q[:,:,0].min(1),q[:,:,0].max(1)
        distances=np.linspace(.025,length-.025,math.ceil(length/.05))
        if road==229 and seg==3:
            distances=np.sort(np.r_[distances,length-6.])
        for s in distances:
            near=np.flatnonzero((minimum<=s)&(maximum>=s))
            portions=sorted((d[0]*16.-8.,d[1]*16.-8.) for j in near
                            if (d:=interval((s,-8.),(s,8.),f[j])))
            merged=[]
            for lo,hi in portions:
                if not merged or lo-merged[-1][1]>1.e-5:
                    merged.append([lo,hi])
                else:
                    merged[-1][1]=max(merged[-1][1],hi)
            run=next(((l,h) for l,h in merged if l<=0<=h),(0.,0.))
            heights=[]
            for y in (-2.25,-1.30,0.,1.30,2.25):
                heights.append(max((d[2] for j in near if (d:=interval((s,y),(s,y),f[j]))),default=-99.))
            x,y=a+s*u
            rows.append([road,seg,*(round(n,6) for n in (s+start,x,y,-run[0],run[1],*heights))])
    write(out/'Sections.csv','road segment s_m x_m y_m mi63_left_m mi63_right_m z_l225 z_l130 z_axis z_r130 z_r225',rows)
    for road in (151,229):
        data=np.array([r for r in rows if r[0]==road])
        print(road,len(data),'min left, right',data[:,5:7].min(0),'z range',data[:,7:].min(),data[:,7:].max(),
              'missing',np.sum(data[:,7:]==-99.),'width below 5.5',np.sum((data[:,5:7]<2.75).any(1)))
        print('lowest',data[data[:,5:7].min(1).argmin()])
    print('stop',*[float(k) for k in min(rows,key=lambda r:abs(r[2]-170.99318529))])
    check(len(rows)==4445 and min(min(r[5:7]) for r in rows)>2.75 and
          min(min(r[7:]) for r in rows)>0.,'review MI63 support')
    return rows


def rise(groups,mesh,lines):
    tri,lo,hi=mesh
    _,_,a,b,start,length=lines[4]
    u=(b-a)/length
    right=np.array([-u[1],u[0]])
    v,=[p for kind,name,mat,p,_ in groups if kind=='deco' and name=='detail_95' and mat==96]
    p=v[:,:2]
    use=((lo<=p.max(0))&(hi>=p.min(0))).all(1)
    local=tri[use].tolist()
    delta=[z-max(d[2] for t in local if (d:=interval((x,y),(x,y),t))) for x,y,z in v]
    s=start+(p-a)@u
    print('MI96 decorative ridge',len(v),'vertices, station',round(s.min(),6),round(s.max(),6),
          'width',round(np.ptp((p-a)@right),5),'height vs MI63 mm',round(min(delta)*1000.,3),round(max(delta)*1000.,3))
    check(.074<max(delta)<.076,'review speed bump')


def main(exe,porches,north,out,after,paths):
    out.mkdir(exist_ok=True,parents=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    files=sources(world,porches,north)
    lines=list(segments(world))
    groups=list(near(world,exe,files,lines))
    mesh=pavement(groups)
    rise(groups,mesh,lines)
    cross_sections(mesh,lines,out)
    obstacles(groups,lines,out)
    import NorthCanopy
    NorthCanopy.test(world,groups,lines,out,after,paths)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('exe','porches','north','out'):
        cli.add_argument(name,type=Path)
    cli.add_argument('--after',type=Path,required=True)
    cli.add_argument('--paths',type=Path,help='actual route samples from NorthLanes.cpp')
    main(**vars(cli.parse_args()))
