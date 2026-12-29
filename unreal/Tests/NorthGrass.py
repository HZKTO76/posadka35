"""Generate or verify the optional D1 meadow layer from rebuilt P35M.
From unreal/, after NorthPavement, Porches, NorthPlants and the tree survey:
python3 -B Tests/NorthGrass.py --out Saved/VergeGrass --sites Saved/TreeClear/Sites.csv
No UE. Vegetation layout is an artistic estimate. Map © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.spatial import cKDTree

from StationSash import read
from ForestCells import coordinates,pitch_keys
from NorthPlants import DATA, EXPECTED, check, parts, write
from NorthLaneSupport import surface
from NorthContinuation import sources, segments

# Upper bound for radial extent of a tuft including 9 cm of wind:
# max radius .550 m times 1.2 plus .09. Clearance adds at least 5 cm.
BUFFER = .80


def hash01(i,j,k):
    n = (i*374761393+j*668265263+k*1274126177)&0xffffffff
    n = ((n^(n>>13))*1274126177)&0xffffffff
    return (n^(n>>16))/4294967296.


def moved_trees(world,path):
    # Full post-placement transform table, including NorthCanopy and TreeMoves.
    moved = coordinates(path)
    omitted = pitch_keys(moved)
    roots,centres = [],[]
    for j,t in enumerate(world['tiles']):
        for g in t['foliage']:
            name = g['mesh']
            for i,(x,y,z,_,scale) in enumerate(g['instances']):
                if t['deco']=='detail_96' and (name,i) in EXPECTED:
                    continue
                if (t['deco'],name,i) in omitted: continue
                if g['trunk']:
                    x,y,z = moved[t['deco'] or f'tile_{j}',name,i]
                else:
                    x,y,z = x*.01,y*.01,z*.01
                if -1630.<x<-1550. and -1290.<y<-1155.:
                    kind = int(name.split('_')[-1])
                    # Spruce stems below 3.5 m in model space are within
                    # .340 m on all three LODs. Birch and shrub exclusion zones cover their lower parts.
                    radius = (.35 if kind>=8 else 1.60 if kind>=5 else 1.75)*scale
                    roots.append((x,y,radius))
                    if j==96 and ((kind==9 and i==85) or (kind==10 and i in (85,86))):
                        centres.append((kind,i,x,y))
    check(len(centres)==3 and ('detail_96','nature_10',86) in moved,'tree positions')
    return np.array(roots),np.array(centres)


def obstacles(world,opt):
    groups = {k:[] for k in ('soil','roads','decor')}
    for name,(kind,file,base) in sources(world,opt.porches,opt.north).items():
        for mat,v,f in parts(file):
            p = v+base
            if (p[:,:2].max(0)<[-1621.,-1285.]).any() or (p[:,:2].min(0)>[-1558.,-1163.]).any():
                continue
            t = p[f]
            idx = ((t[:,:,:2].max(1)>=[-1621.,-1285.])&(t[:,:,:2].min(1)<=[-1558.,-1163.])).all(1)
            if not idx.any():
                continue
            if mat==167 and t[idx,:,2].max() < -1.: # distant water plane
                continue
            # Ground MI78 in detail tiles is garden geometry, not terrain.
            label = 'soil' if (kind,mat)==('mesh',78) else 'roads' if mat in (63,69,75) else 'decor'
            groups[label].append(t[idx])
    return [np.vstack(groups[k]) for k in groups]


def clearance(xy,tri):
    # Exact 2D distance to closed triangles within one metre. Includes
    # degenerates in projection such as vertical fences and wall sections.
    lo,hi = tri[:,:,:2].min(1),tri[:,:,:2].max(1)
    index = cKDTree(xy)
    hits = index.query_ball_point(.5*(lo+hi),1.+.5*(hi-lo).max(1),p=np.inf)
    a = np.repeat(np.arange(len(tri)),[len(h) for h in hits])
    b = np.hstack(hits).astype(int)
    use = ((lo[a]<=xy[b]+1.)&(hi[a]>=xy[b]-1.)).all(1)
    a,b = a[use],b[use]
    q = tri[a,:,:2]
    edge = np.roll(q,-1,axis=1)-q
    delta = xy[b,None]-q
    sides = edge[:,:,0]*delta[:,:,1]-edge[:,:,1]*delta[:,:,0]
    inside = (sides.min(1)>0.)|(sides.max(1)<0.)
    u = np.clip((edge*delta).sum(2)/np.maximum((edge**2).sum(2),1.e-20),0.,1.)
    near = np.linalg.norm(delta-u[:,:,None]*edge,axis=2).min(1)
    distances = np.ones(len(xy))
    np.minimum.at(distances,b,np.where(inside,0.,near))
    return distances


def route(world,opt):
    line = np.array([r.split() for r in subprocess.check_output([opt.axis],input='',text=True).splitlines()[:3401]],float)
    check(line.shape==(3401,2),'centreline')
    values = [(299,line)]
    for r,_,a,b,_,n in segments(world):
        values.append((r,np.linspace(a,b,1+int(np.ceil(n/.04)))))
    return np.concatenate([np.full(len(p),i) for i,p in values]),np.vstack([p for i,p in values])


def pick(world,opt):
    soil,roads,decor = obstacles(world,opt)
    roots,centres = moved_trees(world,opt.sites)
    rid,axis = route(world,opt)
    for stage,count in zip(('Near','Mid','Far'),(436,154,67)):
        for kind in (8,9,10):
            mi,v,f = next(parts(opt.spruce/stage/f'nature_{kind}.p35'))
            stem = v[f[(f<count).all(1)]]
            low = stem[stem[:,:,2].min(1)<3.5]
            check(mi==61 and np.linalg.norm(low[:,:,:2],axis=2).max()<.35,'review trunk clearance')
    # No new rows east of the confirmed original P35F boundary.
    x,y = np.meshgrid(np.arange(-1619,-1560),np.arange(-1283,-1165))
    x,y = x.ravel(),y.ravel()
    j = np.floor(256*hash01(x,y,23)).astype(int)
    k = np.floor(256*hash01(x,y,24)).astype(int)
    xy = np.column_stack([x+j/256.,y+k/256.])
    d,i = cKDTree(axis).query(xy)
    cloud = cKDTree(centres[:,2:]).query(xy)[0]
    # 0.76–0.81 tufts/m² on the two measured bands of road 229.
    # Short falloff near the unverified outer margin, not a rectangular crop.
    edge = np.maximum(np.clip((10.5-d)/2.,0.,1.),np.clip((5.3-cloud)/1.5,0.,1.))
    rate = np.clip(.78+.075*np.sin(x*.63+y*.37),0.,1.)*edge
    use = (d>=4.65)&(hash01(x,y,25)<rate)
    idx = np.flatnonzero(use)
    p = xy[idx]
    road,building = clearance(p,roads),clearance(p,decor)
    stem = np.min(np.linalg.norm(p[:,None]-roots[None,:,:2],axis=2)-roots[None,:,2],axis=1)
    support = [(78,t) for t in soil]
    z = surface(support,p)[2]
    # Omit the stronger MI78 mud mask at driveway approaches.
    (_,vb,ib), = [part for part in read(opt.porches/'city_95.p35') if part[0]==78]
    v = np.frombuffer(vb,'<f4').reshape(-1,9)[:,:3]*.01+np.array(world['tiles'][95]['center'])*.01
    v[:,2] = np.frombuffer(vb,'u1').reshape(-1,36)[:,32]/255.
    triangles = v[np.frombuffer(ib,'<u4').reshape(-1,3)]
    mask = surface([(78,t) for t in triangles],p)[2]
    width = .75+.45*hash01(-y[idx]-1,x[idx],5)
    valid = np.isfinite(z)&np.isfinite(mask)&(mask<.42)&(road>=BUFFER)&(building>=BUFFER)&(stem>=.55*width+.14)
    print('minimum stem clearance with full width and wind',np.min((stem-.55*width-.09)[valid]))
    idx = idx[valid]
    z = z[valid]
    road,building,stem = [a[valid] for a in (road,building,stem)]
    ground_mm = np.rint(z*1000.).astype(int)
    # Match observed local medians of 0.83 for grass and 1.09 for flowers.
    flower = (hash01(x,y,26)<.16)&(d>5.85)
    height = np.clip(.83+.26*flower+.32*(hash01(x,y,27)+hash01(x,y,28)-1.),.4,1.30)
    code = np.rint(1.+(height-.4)*254./.9).astype(int)
    cells = np.column_stack([x,y,j,k,code,3*flower])[idx]
    # Sort by P35F block and source cell so loading needs only one reservation.
    order = np.lexsort((cells[:,0],cells[:,1],cells[:,0]//16,cells[:,1]//16))
    rows = np.column_stack([cells[:,:4],ground_mm,cells[:,4:]])[order]
    for kind,instance,cx,cy in centres:
        dist = np.linalg.norm(xy[idx]-[cx,cy],axis=1)
        check(dist.min()<4.,'no nearby tufts')
        print('tree',int(kind),int(instance),'nearest root',round(dist.min(),4),'within 4 m',sum(dist<4.))
    records = np.column_stack([rid[i[idx]],xy[idx],z,ground_mm-z*1000.,d[idx],road,building,stem])[order]
    write(opt.out/'GrassSafety.csv','road x_m y_m z_m root_delta_mm axis_m road_min_capped_1m '
          'decor_min_capped_1m stem_min_m',records)
    print('Plant counts',len(rows),'per road',[(r,int(sum(records[:,0]==r))) for r in (151,299,229)])
    print('Minimum clearances, metres',records[:,5:].min(0))
    # Assert positive support and zero static road contact on every real mesh vertex.
    for t,name in enumerate(world['meadow'][:4]):
        mi,v,f = next(parts(DATA/'meshes'/(name+'.p35')))
        check(mi==194 and np.linalg.norm(v[:,:2],axis=1).max()<.55,'review meadow radius')
        u = -rows[:,1]-1
        group = rows[np.where(rows[:,6],rows[:,6],np.floor(3.*hash01(u,rows[:,0],11)))==t]
        x0,y0,dx,dy,z0,h,_ = group.T
        yaw = -2.*np.pi*hash01(-y0-1,x0,6)
        scale = .75+.45*hash01(-y0-1,x0,5)
        c,s = (scale*np.cos(yaw))[:,None],(scale*np.sin(yaw))[:,None]
        tx = (x0+dx/256.)[:,None]+v[:,0]*c-v[:,1]*s
        ty = (y0+dy/256.)[:,None]+v[:,0]*s+v[:,1]*c
        tz = z0[:,None]*.001+(.4+.9*(h-1)/254.)[:,None]*v[:,2]
        floor = surface(support,np.column_stack([tx.ravel(),ty.ravel()]))[2].reshape(tz.shape)
        check(np.isfinite(floor).all() and (tz-floor).min(1).max()<0.,'unsupported patch')
        print(name,len(group),len(group)*len(f),'tris, max foot mm',round((tz-floor).min(1).max()*1000.,4))
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/VergeGrass'))
    cli.add_argument('--north',type=Path,default=Path('Saved/North/After'))
    cli.add_argument('--porches',type=Path,default=Path('Saved/Porches/g++-out/After'))
    cli.add_argument('--axis',type=Path,default=Path('Saved/North/NorthPlants'))
    cli.add_argument('--sites',type=Path,required=True)
    cli.add_argument('--spruce',type=Path,default=Path('Saved/SpruceCollar/Final'))
    cli.add_argument('--check',type=Path)
    opt = cli.parse_args()
    opt.out.mkdir(parents=True,exist_ok=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    cells = pick(world,opt)
    rows = ['// Generated by Tests/NorthGrass.py. Modelled verge, not surveyed vegetation.',
            '// Map data © OpenStreetMap contributors, ODbL 1.0.',
            '#pragma once','#include "PosadkaFlora.h"','','namespace PosadkaFlora','{',
            'inline constexpr Seed NorthGrass[]={']
    for cell in cells:
        rows.append('    {'+','.join(map(str,cell))+'},')
    data = '\n'.join(rows+['};','}',''])
    (opt.out/'PosadkaNorthGrass.h').write_text(data,encoding='utf-8')
    if opt.check:
        check(opt.check.read_text(encoding='utf-8')==data,'grass patch changed')


if __name__=='__main__':
    main()
