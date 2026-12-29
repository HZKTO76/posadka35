"""Candidate bank placements at existing MI167 and MI75 contacts, metres UE.
From unreal/ after StreamPlants, Walk and final Near/Mid/Far spruce exports:
python3 -B Tests/BankSites.py --stream Saved/StreamVerify --end Saved/NorthEnd --sites Saved/SquareRender/Sites.csv --out Saved/BankSites
© OpenStreetMap contributors, ODbL 1.0. Vegetation placement is procedural.
"""
import argparse
import csv
import json
import os
import subprocess
import tempfile
from pathlib import Path
import sys

import numpy as np
from scipy.spatial import cKDTree

from FenceShrub import objects,plant
from ForestCells import coordinates
from NorthCanopy import static_pairs
from NorthPlants import DATA,EXPECTED,check,parts,write
from PitchSurvey import excluded

from SpruceCollar import contacts,mix
from SpruceSoil import configure,files
from StadiumPreview import entries
from StreamPlants import Surface
from TreeMove import collect,distance,matrix,roads,soil_z,split,occupied
from TreeRoofs import geometry


def live_sites(world,folder):
    previous=coordinates(folder/'Sites.csv')
    shrubs=entries(folder/'ShrubMoves.csv' if (folder/'ShrubMoves.csv').exists() else Path('Saved/Walk/ShrubMoves.csv'))
    dropped=excluded()|{(96,*k) for k in EXPECTED}
    rows=[]
    for tile,owner in enumerate(world['tiles']):
        for group in owner['foliage']:
            model=group['mesh']
            for i,(x,y,z,angle,scale) in enumerate(group['instances']):
                key=(tile,model,i)
                if key in dropped:continue
                p=np.array([x,y,z])*.01
                if group['trunk']:p=np.array(previous[owner['deco'] or f'tile_{tile}',model,i])
                if key in shrubs:p=np.array([float(shrubs[key]['new_'+k+'_cm']) for k in 'xyz'])*.01
                rows.append((tile,model,i,*p,angle,scale))
    check(len(rows)==84883,'review previous placements')
    return rows,np.array([r[3:6] for r in rows])


def surface(scene,folder):
    ground=[]
    water=[]
    for _,key,path,o in scene:
        if key=='deco':
            file=folder/'After'/path.name
            if file.is_file():
                (mi,v,f),=parts(file)
                check(mi==167,'unexpected stream section')
                water.append(v[f]+o)
        else:ground.extend(v[f]+o for mi,v,f in parts(path) if mi==78)
    check(len(water)==16,'wrong stream tiles')
    soil=Surface(np.vstack(ground))
    stream=Surface(np.vstack(water))
    # Approximate shoreline witnesses only. Every proposed new centre clears
    # the entire MI167 footprint, including all submerged edges.
    xyz,idx=np.unique(stream.t.reshape(-1,3),axis=0,return_inverse=True)
    dz=xyz[:,2]-soil.height(xyz[:,:2])
    t=stream.t
    h=dz[idx].reshape(t.shape[:2])
    u=np.roll(h,1,axis=1)
    edge=(u>0.)!=(h>0.)
    p=t[edge]
    q=np.roll(t,1,axis=1)[edge]
    shore=(p+(q-p)*(h[edge]/(h[edge]-u[edge]))[:,None]).reshape(-1,2,3)
    return stream,soil,shore[:,[0,1,1],:]


def extent(shape):
    return max(np.linalg.norm(t[:,:,:2],axis=2).max() for _,t,_ in shape)


def nearest(opt,world,i,rows,xyz,chunks,route,radius):
    r=rows[i]
    p=xyz[i].copy()
    own=np.array(world['tiles'][r[0]]['center'][:2])*.01
    shape=objects(opt.near,r[1])
    plant_3d=np.vstack([q for _,q,_ in shape])@matrix(r)
    wind=.04 if 8<=int(r[1][7:])<=10 else .09
    body=geometry(opt.near,r[1])[0]@matrix(r) if len(shape)>1 else plant_3d
    low=body[body[:,:,2]<.2]
    stem=max(np.linalg.norm(low[:,:2],axis=1).max(),.22*r[-1])
    radius_water=stem+wind+.20
    solid=np.vstack([chunks[k] for k in ('mesh','deco','road')])
    water=chunks['water']
    # Cheap lattice screen, followed by exact projected triangle checks.
    j,k=np.meshgrid(np.arange(-150,151),np.arange(-150,151))
    keep=(j*j+k*k<=150**2)
    if len(solid):keep&=occupied(solid,p[:2])[k+320,j+320]>=radius[i]-.01
    keep&=occupied(water,p[:2])[k+320,j+320]>=radius_water-.21
    offsets=np.column_stack((j[keep],k[keep]))
    q=p[:2]+.1*offsets[np.argsort((offsets**2).sum(1),kind='stable')]
    q=q[abs(q-own).max(1)+radius[i]+.20<=130.]
    if route.query(p[:2])[0]<19.+radius[i]:
        q=q[route.query(q)[0]>=radius[i]+3.01]
    n=np.where((np.linalg.norm(xyz[:,:2]-p[:2],axis=1)<15.+radius[i]+radius+.25)&(np.arange(len(rows))!=i))[0]
    for idx in n:
        q=q[np.linalg.norm(q-xyz[idx,:2],axis=1)>=radius[i]+radius[idx]+.2]
    for point in q:
        if distance(point,solid)<radius[i]+.20 or distance(point,water)<radius_water:continue
        z=soil_z(point,chunks['soil'])-.05
        if not np.isfinite(z):continue
        target=np.round([*point,z],5)
        if static_pairs(plant_3d+target,water,wind+.03):continue
        return target
    return None


def solve(opt,folder):
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    rows,positions=live_sites(world,opt.sites.parent if opt.sites else Path('Saved/Walk'))
    scene=list(files(opt,world))
    stream,soil,shore=surface(scene,folder)
    seeds=entries_filtered(folder/'StreamPlants.csv')
    lookup={r[:3]:i for i,r in enumerate(rows)}
    ids=[lookup[k] for k in seeds]
    route=roads(world)
    chunks=collect(scene,positions[ids,:2])
    widths={name:extent(objects(opt.near,name)) for name in set(r[1] for r in rows)}
    radius=np.array([widths[r[1]]*r[-1]+(.04 if 8<=int(r[1][7:])<=10 else .09) for r in rows])
    old=positions.copy()
    fixes=[]
    audit=[]
    edges=[]
    by_site={}
    for i,chunk in zip(ids,chunks):
        r=rows[i]
        key=r[:3]
        p=old[i]
        rec=seeds[key]
        q=split(chunk)
        q['water']=stream.t[stream.tree.query_ball_point(p[:2],stream.radius+40.,p=np.inf)]
        by_site[i]=q
        check(np.max(abs(p-np.array([float(rec[k+'_m']) for k in 'xyz'])))<.00001,'input drift')
        centre=stream.height(p[None,:2])[0]>soil.height(p[None,:2])[0]
        check(centre==bool(int(rec['wet_centre'])),'centre witness')
        bank=distance(p[:2],shore)*(1 if centre else -1)
        rail=rec['rail_23m']=='1'
        if rail:check(distance(p[:2],q['road'])<.0001,'ballast witness')
        depth=reach=hits=0
        if rec['kind']=='tree':
            stem=geometry(opt.near,r[1])[0]@matrix(r)+p
            a,_,w,_=contacts(stem,q['water'])
            samples=mix(stem[a],w)
            wet=samples[samples[:,2]>soil.height(samples[:,:2])]
            hits=len(wet)
            check(hits==int(rec['wet_stem_hits']) and hits,'stem witnesses')
            depth=(wet[:,2]-soil.height(wet[:,:2])).max()
            reach=max(distance(t[:2],shore) for t in wet)
        # Leave light shoreline contact alone when the tree centre is dry.
        # The exception is the spruce with 64 edge hits, 28 cm inside the water.
        keep=not rail and not centre and depth<.003 and reach<.02
        edges.append([*key,int(centre),int(rail),round(bank,5),hits,round(depth*1000.,4),round(reach*1000.,4),int(keep)])
        if keep:continue
        answer=nearest(opt,world,i,rows,positions,q,route,radius)
        check(answer is not None,'no safe placement '+str(key))
        positions[i]=answer
        fixes.append(i)
    check([rows[i][:3] for i in ids if i not in fixes]==[(139,'nature_7',16)],'review grazing contacts')
    check(len(fixes)==22,'placement count')
    # Validate against the final positions, including all other candidates.
    city=json.loads((DATA/'osm.json').read_bytes())
    lanes=[]
    for lane in city['L']:
        line=np.asarray(lane[3])[:,::-1]*[1.,-1.]
        lanes.extend(zip(line,line[1:]))
    paths=np.asarray(lanes)[:,[0,1,1]]
    for i in fixes:
        r=rows[i]
        p=positions[i]
        t=matrix(r)
        q=by_site[i]
        tree=5<=int(r[1][7:])<=10
        obj=objects(opt.near,r[1])
        shape=np.vstack([tri for _,tri,_ in obj])@t+p
        wind=.04 if 8<=int(r[1][7:])<=10 else .09
        if tree:
            ring=geometry(opt.near,r[1])[0]
            bottom=np.unique(ring[ring[:,:,2]<-.25],axis=0)
        else:bottom=plant(r[1])[2]
        pts=bottom@t+p
        root_depth=(soil.height(pts[:,:2])-pts[:,2]).min()
        z=soil.height(p[None,:2])[0]-p[2]
        check(abs(z-.05)<1.e-5 and root_depth>.02,'unsupported root')
        # No contact with the fitted stream, including its submerged edges,
        # for any bark, branches or leaves in all three conifer levels.
        water_gap=distance(p[:2],q['water'])-.22*r[-1]
        check(not static_pairs(shape,q['water'],wind+.03),'plant/water contact')
        box=np.array(world['tiles'][r[0]]['center'][:2])*.01
        tile=130.-abs(p[:2]-box).max()-radius[i]
        neighbour=np.linalg.norm(positions[:,:2]-p[:2],axis=1)-radius-radius[i]
        neighbour[i]=np.inf
        other=neighbour.min()
        stat=np.vstack([q[k] for k in ('mesh','deco','road')])
        dry=min(28.,distance(p[:2],stat))-radius[i]
        road=min(28.,distance(p[:2],q['road']))-radius[i]
        route_gap=route.query(p[:2])[0]-2.81-radius[i]
        lane=distance(p[:2],paths)-2.75-radius[i]
        check(min(water_gap,tile,other,dry,road,route_gap,lane)>.19999,'insufficient clearance')
        shift=np.linalg.norm(p[:2]-old[i,:2])
        check(0.<shift<=15. and radius[i]<7.,'outside verified region')
        audit.append([*r[:3],*np.round([shift,z,root_depth,water_gap,dry,road,route_gap,lane,tile,other],6)])
    opt.out.mkdir(exist_ok=True,parents=True)
    write(opt.out/'BankSurvey.csv','tile name instance wet_centre rail signed_bank_m bark_hits depth_mm reach_mm retain',edges)
    write(opt.out/'BankClear.csv','tile name instance shift_m depth_m bottom_cover_m capsule_water_gap_m static_gap_m '
          'road_gap_m road_axis_gap_m lane_gap_m tile_gap_m neighbour_gap_m',audit)
    write(opt.out/'BankMoves.csv','tile name instance old_x_cm old_y_cm old_z_cm new_x_cm new_y_cm new_z_cm',
          [[*rows[i][:3],*[f'{x:.3f}' for x in np.r_[old[i],positions[i]]*100.]] for i in fixes])
    emit(opt.out/'PosadkaTreeBank.h',fixes,rows,old,positions)
    replay(opt.out,rows,old,positions,fixes)
    a=np.array([r[3:] for r in audit])
    print('23 candidates, unchanged 139 nature_7 #16, adjusted',len(fixes))
    print('shift min / median / max',np.quantile(a[:,0],[0.,.5,1.]))
    print('minimum clearances as BankClear.csv',a[:,1:].min(0))


def entries_filtered(file):
    with file.open(encoding='utf-8') as f:
        rows=[r for r in csv.DictReader(f) if r['kind'] in ('tree','shrub')]
    data={(int(r['tile']),r['name'],int(r['instance'])):r for r in rows}
    check(len(data)==len(rows)==23,'new survey required')
    return data


def emit(path,fixes,rows,old,new):
    text="""// Generated by Tests/BankSites.py. World centimetres. Existing procedural
// placements at the fitted MI167 stream and one MI75 rail crossing.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeBank
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
"""
    for i in fixes:
        tile,name,n=rows[i][:3]
        coord=','.join(f'{x:.3f}' for x in np.r_[old[i],new[i]]*100.)
        text+=f'    {{{name[7:]},{coord}}}, // detail_{tile}, {n}\n'
    text+="""};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
"""
    path.write_bytes(text.encode('utf-8'))


def replay(folder,rows,old,new,fixes):
    code=r"""
#include "PosadkaTreeBank.h"
#include <iostream>
#include <iomanip>
#include <limits>
int main()
{
    using PosadkaTreeBank::Place;
    for(const auto& C:PosadkaTreeBank::Changes)
    {
        double X=C.X,Y=C.Y,Z=C.Z;
        if(Place(C.Kind+1,X,Y,Z)) return 1;
        Y+=.01;
        if(Place(C.Kind,X,Y,Z)) return 2;
        X=std::numeric_limits<double>::quiet_NaN();
        if(Place(C.Kind,X,Y,Z)) return 3;
    }
    std::cout<<std::setprecision(17);
    int Kind,Index=0;
    double X,Y,Z;
    while(std::cin>>Kind>>X>>Y>>Z)
    {
        if(Place(Kind,X,Y,Z))
        {
            std::cout<<Index<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
            if(Place(Kind,X,Y,Z)) return 4;
        }
        ++Index;
    }
    return std::cin.eof() && std::cout && Index==84883 ? 0:5;
}
"""
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        exe=Path(tmp)/'BankSites.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Wshadow','-Werror',
                        '-pedantic','-I'+str(folder),'-ISource/Posadka35','-x','c++','-','-o',exe],
                       input=code,text=True,check=True)
        data=''.join(f'{r[1][7:]} {x} {y} {z}\n' for r,(x,y,z) in zip(rows,old*100.))
        out=subprocess.check_output([exe],input=data,text=True)
    changes=np.fromstring(out,sep=' ').reshape(-1,4)
    idx=changes[:,0].astype(int)
    check(sorted(idx)==sorted(fixes) and np.max(abs(new[idx]-.01*changes[:,1:]))<1.e-8,'C++ placement drift')


if __name__=='__main__':
    parser=argparse.ArgumentParser(add_help=False)
    parser.add_argument('--stream',type=Path,default=Path('Saved/StreamVerify'))
    extra,rest=parser.parse_known_args()
    sys.argv[1:]=rest
    opt=configure()
    solve(opt,extra.stream)
