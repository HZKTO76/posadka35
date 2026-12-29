"""Contact of all ten detail_40 posts with the exported ground and ballast.
From unreal/ after Tests/SouthPosts.cpp run python3 -B Tests/SouthPosts.py
Optionally add --track Saved/South/After to check the next rail pass.
© OpenStreetMap contributors, ODbL 1.0. World distances in metres unless marked.
"""
import argparse
import csv
from pathlib import Path
import xml.etree.ElementTree as ET

import numpy as np

from CityLinks import interval
from KharovskReference import OSM
from KharovskScale import calibration
from KharovskStation import area,clip,cross
from NorthPlants import DATA,check,parts,read,write

TARGET={(0,1):.72,(4,1):.08}
STEMS=('city_40','detail_40')


def save(out,name,head,rows):
    write(out/(name+'.csv'),head,([round(float(x),8) if isinstance(x,(float,np.floating)) else x
                                    for x in row] for row in rows))


def load(folder):
    raw={}
    mesh={}
    for name in STEMS:
        path=folder/(name+'.p35')
        raw[name]=list(read(path))
        mesh[name]=list(parts(path))
        check(len(raw[name])==8,'section count')
    return raw,mesh


def unchanged(before,after,track):
    allowed={('detail_40',76),('city_40',71),('city_40',75)} if track else {('detail_40',71)}
    for name in STEMS:
        for a,b in zip(before[name],after[name]):
            check(a[0]==b[0],'material order')
            if (name,a[0]) not in allowed:
                check(a==b,('unrelated change',name,a[0]))
    if track:
        return
    old,new=before['detail_40'][2],after['detail_40'][2]
    check(old[0]==71 and old[2]==new[2] and len(old[1])==len(new[1]),'post section changed')
    expected=np.frombuffer(old[1],'<f4').reshape(-1,9).copy()
    # Infer the bottom from the original coordinates, independently of C++ slots.
    for (portal,side),length in TARGET.items():
        start=portal*72+side*24
        z=expected[start:start+24,2]
        low=z==z.min()
        check(low.sum()==12,'bottom row')
        z[low]-=length*100
    check(expected.tobytes()==new[1],'unexpected vertex edit, height or attribute')


def surfaces(world,mesh):
    # Include overlapping ground from adjacent tiles. Identify every face in local order.
    layers=[]
    for i,tile in enumerate(world['tiles']):
        if not tile['mesh']:continue
        origin=np.asarray(tile['center'])*.01
        if i==40:
            source=mesh[STEMS[0]]
        else:
            source=parts(DATA/'meshes'/(tile['mesh']+'.p35'))
        for mi,v,f in source:
            if mi not in (63,70,75,78):continue
            p=v+origin
            if np.any(p[:,:2].max(0)<[550,320]) or np.any(p[:,:2].min(0)>[762,382]):continue
            tri=p[f]
            layers.append((i,mi,tri,tri[:,:,:2].min(1),tri[:,:,:2].max(1)))
    return layers


def elevations(layers,p):
    hits=[]
    for i,mi,tri,lo,hi in layers:
        for j in np.flatnonzero(((lo<=p[:2])&(hi>=p[:2])).all(1)):
            hit=interval(p,p,tri[j])
            if hit:hits.append((hit[2],i,mi,j))
    check(any(row[2]==78 for row in hits),'missing ground')
    return max(hits),max(row for row in hits if row[2]==78)


def prism(tri,corners):
    poly=list(tri)
    for a,b in zip(corners,np.roll(corners,-1,axis=0)):
        poly=clip(poly,lambda p:cross(a,b,p))
    return poly


def check_foot(mesh,origin,corners,layers,portal,limit):
    # One unbroken terrain triangle under the whole footprint certifies
    # the minimum over its interior, including any area without ballast.
    rows=[]
    low,high=corners.min(0),corners.max(0)
    for tile,mi,tri,a,b in layers:
        if mi!=78:continue
        for index in np.flatnonzero(((a<=high[:2])&(b>=low[:2])).all(1)):
            poly=prism(tri[index],corners)
            if area(poly)>1.e-10:
                rows.append((tile,index,area(poly),min(p[2] for p in poly)-low[2]))
    check(len(rows)==1 and rows[0][0]==40 and abs(rows[0][2]-area(list(corners)))<1.e-9,'ground coverage')
    # Clip the downward extension against all other surfaces in these two meshes.
    # Skip the twelve faces of the post under test, identified by footprint().
    if limit>low[2]:
        for name in STEMS:
            for mi,v,f in mesh[name]:
                if name=='city_40' and mi in (75,78):continue
                tri=v[f]+origin
                use=((tri.min(1)<=np.r_[high[:2],limit-1.e-6])&(tri.max(1)>=low)).all(1)
                if name=='detail_40' and mi==71:
                    use[portal*36+12:portal*36+24]=False
                for t in tri[use]:
                    poly=prism(t,corners)
                    check(not poly or min(p[2] for p in poly)>=limit-1.e-6 or
                          max(p[2] for p in poly)<low[2],('obstruction',portal,name,mi))
    return rows[0]


def footprint(mesh,portal,side,origin):
    mi,v,f=mesh['detail_40'][2]
    start=72*portal+24*side
    pos=v[start:start+24]
    faces=f[36*portal+12*side:36*portal+12*(side+1)]
    check(mi==71 and np.array_equal(np.unique(faces),np.arange(start,start+24)),'support order')
    unique,counts=np.unique(pos,axis=0,return_counts=True)
    check(len(unique)==8 and np.all(counts==3),'split corner')
    z=np.unique(unique[:,2])
    check(len(z)==2,'post levels')
    foot=unique[unique[:,2]==z[0]]+origin
    center=foot.mean(0)
    order=np.arctan2(*(foot-center)[:,:2].T[::-1])
    foot=foot[np.argsort(order)]
    check(abs(area(list(foot))-.056)<1.e-5,'support footprint')
    return center,foot


def nearest_rails(reg,coords,centers,out):
    # Horizontal registration only. No height inference from the map.
    root=ET.parse(OSM).getroot()
    candidates=[]
    for way in root.iter('way'):
        tags={x.get('k'):x.get('v') for x in way.iter('tag')}
        if tags.get('railway')!='rail':continue
        xy=np.array([[s,-e] for e,s in (reg.original(*coords[int(n.get('ref'))]) for n in way.iter('nd'))])
        a=xy[:-1]
        d=np.diff(xy,axis=0)
        valid=(d*d).sum(1)>0
        a,d=a[valid],d[valid]
        if len(d):candidates.append((a,d,way.get('id'),way.get('timestamp'),tags.get('service','')))
    rows=[]
    for portal,c in centers:
        distances=[]
        for a,d,way,stamp,service in candidates:
            t=np.clip(((c[:2]-a)*d).sum(1)/(d*d).sum(1),0.,1.)
            gap=np.linalg.norm(c[:2]-a-t[:,None]*d,axis=1).min()
            distances.append((gap,way,stamp,service))
        rows.append([portal,*c[:2],*reg.geographic(*c[:2]),*min(distances)])
    save(out,'SouthPostMap','portal x_m y_m estimated_lat estimated_lon nearest_rail_m osm_way timestamp service',rows)


def run(opt):
    reg,coords,_,_,_,_,world=calibration()
    origin=np.array(world['tiles'][40]['center'])*.01
    check(np.array_equal(origin,[650.,390.,0.]),'tile origin')
    opt.out.mkdir(parents=True,exist_ok=True)
    stages=[('Before',opt.before),('Posts',opt.after)]
    if opt.track:stages.append(('Track',opt.track))
    old=None
    originals={}
    centers=[]
    samples=[]
    summary=[]
    with (opt.survey/'PostFeet.csv').open(encoding='utf8') as stream:
        survey={(int(r['portal']),int(r['post']=='far')):r for r in csv.DictReader(stream) if r['tile']=='40'}
    for label,src in stages:
        raw,mesh=load(src)
        if old:unchanged(old,raw,label=='Track')
        old=raw
        layers=surfaces(world,mesh)
        for portal in range(5):
            for side in (0,1):
                key=portal,side
                c,foot=footprint(mesh,portal,side,origin)
                if label=='Before':originals[key]=c[2]
                base=originals[key]
                name=('near','far')[side]
                depths=[]
                for idx,p in enumerate(np.vstack((c,foot))):
                    (top,tile,material,face),ground=elevations(layers,p)
                    depth=top-c[2]
                    if idx:depths.append(depth)
                    samples.append([label,portal,name,idx,*p,tile,material,face,top,ground[0],depth*1000])
                low,high=min(depths),max(depths)
                if label=='Before':
                    ref=survey[key]
                    check(abs(low-float(ref['corner_min_m']))<1.e-6 and
                          abs(high-float(ref['corner_max_m']))<1.e-6,'baseline differs from PostFeet')
                if key not in TARGET:
                    check(low>0.,('exposed original support',portal,name))
                    continue
                if label=='Before':centers.append((portal,c))
                tile,face,area_m2,ground_min=check_foot(mesh,origin,foot,layers,portal,base)
                if label=='Before':
                    check(high<0.,'unexpected existing contact')
                else:
                    check(ground_min>.059 and low>.059,'insufficient cover')
                summary.append([label,portal,tile,face,area_m2,base,c[2],(base-c[2])*1000,
                                low*1000,high*1000,ground_min*1000])
                print(label,portal,'min/max depth mm',round(low*1000,3),round(high*1000,3),
                      'terrain depth mm',round(ground_min*1000,3))
    save(opt.out,'SouthPostSamples','stage portal side sample x_m y_m base_m tile mi face top_m ground_m depth_mm',samples)
    save(opt.out,'SouthPostContact','stage portal tile ground_face footprint_m2 before_m base_m lowered_mm '
         'min_corner_depth_mm max_corner_depth_mm min_terrain_depth_mm',summary)
    nearest_rails(reg,coords,centers,opt.out)


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--before',type=Path,default=Path('Saved/South/Before'))
    ap.add_argument('--after',type=Path,default=Path('Saved/South/Posts'))
    ap.add_argument('--track',type=Path)
    ap.add_argument('--survey',type=Path,default=Path('Docs/Handoff/Kharovsk/Catenary'))
    ap.add_argument('--out',type=Path,default=Path('Saved/South'))
    run(ap.parse_args())
