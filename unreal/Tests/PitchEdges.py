"""Validate the actual C++ P35M on the city ground. Intersection extrema, not a regular sample grid.
All lengths in metres. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree

from PitchSurface import ground,outline,check,parts,DATA,CENTRE,BASIS
from PitchSurvey import signed
from NorthPlants import write
from ShrubSearch import heights
from StationSash import read


def cross(a,b):
    return a[...,0]*b[...,1]-a[...,1]*b[...,0]


def crossing(edge,other):
    """Directed edge pairs in XY. Linear height on each edge, incl. T-junctions."""
    d=edge[:,1]-edge[:,0]
    e=other[:,1]-other[:,0]
    first=cKDTree(edge.mean(1)[:,:2])
    second=cKDTree(other.mean(1)[:,:2])
    r=.5*(np.linalg.norm(d[:,:2],axis=1).max()+np.linalg.norm(e[:,:2],axis=1).max())
    pairs=first.sparse_distance_matrix(second,r+.0001,output_type='coo_matrix')
    i,j=pairs.row,pairs.col
    delta=other[j,0]-edge[i,0]
    div=cross(d[i],e[j])
    a=cross(delta,e[j])/np.where(div!=0,div,1.)
    b=cross(delta,d[i])/np.where(div!=0,div,1.)
    good=(abs(div)>1.e-12)&(a>=0.)&(b>=0.)&(a<=1.)&(b<=1.)
    return (edge[i[good],0]+d[i[good]]*a[good,None],other[j[good],0]+e[j[good]]*b[good,None])


def unique(tri):
    edge=tri[:,[[0,1],[1,2],[2,0]]].reshape(-1,2,3)
    rev=(edge[:,0,0]>edge[:,1,0])|((edge[:,0,0]==edge[:,1,0])&(edge[:,0,1]>edge[:,1,1]))
    edge[rev]=edge[rev,::-1]
    return np.unique(edge,axis=0,return_counts=True)


def verify(out):
    world,xy,_=outline()
    src=DATA/'meshes/city_66.p35'
    dst=out/src.name
    intact=lambda path:[(k,bytes(v),bytes(f)) for k,v,f in read(path) if k!=1]
    check(intact(src)==intact(dst),'surrounding geometry differs')
    (_,vb,ib),=[s for s in read(dst) if s[0]==1]
    data=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
    faces=np.frombuffer(ib,'<u4').reshape(-1,3)
    offset=np.array(world['tiles'][66]['center'])*.01
    v=data[:,:3]*.01+offset
    uv=(v[:,:2]-CENTRE)@BASIS.T
    check(abs(uv-data[:,6:8]).max()<.00004,'incorrect UV0 scale')
    check(np.max(abs(np.linalg.norm(data[:,3:6],axis=1)-1.))<1.e-6,'non-unit normals')
    tri=v[faces]
    n=np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
    area=n[:,2]*.5
    grade=np.linalg.norm(n[:,:2],axis=1)/n[:,2]
    check(area.min()>.01 and max(grade)<.105,'winding or grade')
    n=n/np.linalg.norm(n,axis=1)[:,None]
    check((data[faces,3:6]*n[:,None]).sum(2).min()>.995,'hard edge')
    soil=ground(world,xy)
    edges,k=unique(tri)
    boundary=edges[k==1]
    check(k.max()==2 and len(v)-len(edges)+len(tri)==1 and len(boundary)==419,'nonmanifold')
    perimeter=np.unique(boundary.reshape(-1,3),axis=0)
    control=cKDTree(perimeter[:,:2]).query(xy)[0]
    check(max(control)<.00075 and abs(signed(perimeter[:,:2],xy)).max()<.00075,'registration')
    write(out/'PitchRegistration.csv','node old_m new_m',[[r[0],r[-1],d] for r,d in zip(
          np.loadtxt('Docs/Handoff/Kharovsk/Pitch/PitchNodes.csv',delimiter=',',skiprows=1,dtype=str),control)])
    s=np.unique(soil.reshape(-1,3),axis=0)
    t=heights(tri,s[:,:2])-s[:,2]
    s=s[np.isfinite(t)]
    t=t[np.isfinite(t)]
    low=v[:,2]-heights(soil,v[:,:2])
    se,_=unique(soil)
    a,b=crossing(edges,se)
    check(np.max(abs(a[:,:2]-b[:,:2]))<1.e-8,'edge intersection')
    diff=np.concatenate([low,t,a[:,2]-b[:,2]])
    a_all=a
    a,b=crossing(boundary,se)
    lip=np.concatenate([a[:,2]-b[:,2],perimeter[:,2]-heights(soil,perimeter[:,:2])])
    print('area m²',sum(area),'min m²',min(area),'maximum grade',max(grade))
    print('source controls m median max',np.median(control),max(control))
    print(len(diff),'overlay extrema m',min(diff),max(diff),'outer seam',min(lip),max(lip))
    print("maximum fill by source vertex",v[low.argmax()],uv[low.argmax()],max(low),"soil",max(t),"crossing",max(diff[len(low)+len(t):]))
    # Only the level 8.24 m sockets cross the natural ~2.1% transverse grade.
    # The downhill side needs the bed plus 4.12 m x 2.2% of levelling fill.
    local=abs((np.vstack([v,s,a_all])[:,:2]-CENTRE)@BASIS.T)
    pads=(abs(local[:,0]-48.)<3.5)&(local[:,1]<7.4)
    check(diff.min()>.001 and max(diff[~pads])<.16 and max(diff[pads])<.113+4.12*.022 and
          max(lip)<.008,'raised edge or ground through surface')
    # Prove all other collidable faces in the mapped footprint stay outside in XY.
    nearby=[]
    for j,tile in enumerate(world['tiles']):
        o=np.array(tile['center'])*.01
        if not tile['mesh'] or (abs(o[:2]-CENTRE)>[270,210]).any(): continue
        for mi,pts,faces in parts(DATA/'meshes'/(tile['mesh']+'.p35')):
            if mi==78 or (j==66 and mi==1): continue
            t=pts[faces]+o
            test=((t[:,:,:2].max(1)>xy.min(0))&(t[:,:,:2].min(1)<xy.max(0))).all(1)
            if not test.any():continue
            q=t[test]
            u,w=crossing(unique(q)[0],boundary)
            inside=signed(q.reshape(-1,3)[:,:2],xy)<0.
            covering=np.isfinite(heights(q,perimeter[:,:2])).sum()
            nearby.append((j,mi,len(q),inside.sum(),len(u),covering))
    print('Overlapping AABBs',nearby)
    check(not any(sum(row[3:]) for row in nearby),'paving overlap')
    write(out/'PitchSeam.csv','area_m2 min_tri_m2 max_grade controls_med_m controls_max_m samples min_gap_m max_gap_m lip_min_m lip_max_m bytes_delta',
          [[area.sum(),area.min(),max(grade),np.median(control),max(control),len(diff),min(diff),max(diff),min(lip),max(lip),
            dst.stat().st_size-src.stat().st_size]])


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    verify(parser.parse_args().out)
