"""After Goal.cpp run python3 -B Tests/GoalProfile.py Saved/RootGoal/After
[--pitch path/to/city_66.p35]. Centimetres unless indicated. Pre-UE P35M only.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

from NorthPlants import DATA, check, parts, read, write
from ShrubSearch import heights
from SpruceCollar import ray


def section(file):
    (_,vb,ib),=[r for r in read(file) if r[0]==66]
    v=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
    f=np.frombuffer(ib,'<u4').reshape(-1,3).astype(int)
    return v,f


def topology(xyz):
    """Merge positions at physical seams only, before checking watertightness."""
    pts,inv=np.unique(xyz.reshape(-1,3),axis=0,return_inverse=True)
    faces=inv.reshape(-1,3)
    edges=np.stack((faces,np.roll(faces,1,axis=1)),axis=-1).reshape(-1,2)
    check(len(np.unique(edges,axis=0))==len(edges),'repeated oriented edge')
    pair,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    check((count==2).all(),'open or nonmanifold edge')
    graph=coo_matrix((np.ones(len(edges)),edges.T),shape=(len(pts),)*2)
    total,labels=connected_components(graph,directed=False)
    check(total==5,'expect a frame and two sleeves with two seals')
    volumes=[]
    for i in range(total):
        q=labels[faces[:,0]]==i
        v=xyz[q]
        a,b,c=(v-v[0,0]).transpose(1,0,2)
        volume=np.einsum('ij,ij->',a,np.cross(c,b))/6.
        check(volume>0.,'inverted component')
        volumes.append(volume)
    return faces,sorted(volumes),len(pair)


def intersections(xyz,faces):
    """Strict transverse edge hits, excluding incident faces and coplanar pairs."""
    rings=xyz.reshape(-1,128,3,3)
    lo=rings.min((1,2))
    hi=rings.max((1,2))
    a,b=np.nonzero(((lo[:,None]<=hi)&(hi[:,None]>=lo)).all(2))
    minimum,maximum=xyz.min(1),xyz.max(1)
    pairs=[]
    for u,v in zip(a,b):
        if u>v:
            continue
        first=slice(u*128,u*128+128)
        other=slice(v*128,v*128+128)
        i,j=np.nonzero(((minimum[first,None]<=maximum[other])&(maximum[first,None]>=minimum[other])).all(2))
        i+=u*128
        j+=v*128
        keep=(i<j)&~(faces[i,:,None]==faces[j,None,:]).any((1,2))
        if keep.any():
            pairs.append(np.c_[i[keep],j[keep]])
    pairs=np.vstack(pairs)
    hits=0
    for start in range(0,len(pairs),4096):
        i,j=pairs[start:start+4096].T
        for first,other in ((i,j),(j,i)):
            x,y=xyz[first],xyz[other]
            t,bary=ray(x,np.roll(x,-1,axis=1)-x,y[:,None])
            hits+=int(((t>1.e-7)&(t<1.-1.e-7)&(bary.min(-1)>1.e-7)).sum())
    check(not hits,'nonadjacent triangles cross')
    return len(pairs)


def dimensions(tile,pitch,world,output):
    path=f'detail_{tile}.p35'
    original=DATA/'meshes'/path
    source,index=section(original)
    v,f=section(output/path)
    first=704 if tile==14 else 192
    old=source[index[first:first+36],:3].reshape(3,36,3)
    old_lo=old.min(1)
    old_hi=old.max(1)
    old_w=old_lo[0,1]-old_hi[1,1]
    old_h=old_lo[2,2]-old_lo[0,2]
    check(np.allclose([old_w,old_h],[710.,235.],atol=.002),'changed input goal')
    frame=np.vstack((f[first:first+36],f[len(index):]))
    data=v[frame]
    check(len(frame)==14720 and len(np.unique(frame))==8128,'revisit goal rings')
    local=data[:,:,:3]
    n=np.cross(local[:,2]-local[:,0],local[:,1]-local[:,0])
    area=np.linalg.norm(n,axis=1)
    check(area.min()>.01,'degenerate triangle')
    alignment=np.einsum('ij,ikj->ik',n/area[:,None],data[:,:,3:6])
    check(alignment.min()>.89 and abs(np.linalg.norm(data[:,:,3:6],axis=2)-1.).max()<2.e-6,
          'review pipe normals')
    finish=-12.-data[:,:,6:8]
    check((finish>=0.).all() and (finish<=1.).all() and finish[:,:,1].max()>.71,'MI66 finish')
    faces,vol,edges=topology(local)
    pairs=intersections(local,faces)
    # Recover the local frame independently from the explicit survey direction.
    sign=1. if tile==14 else -1.
    L=np.array([1.,.103])/np.hypot(1.,.103)
    axes=np.stack((L,[-L[1],L[0]]),axis=1)
    axis=np.array([-53000.,-2700.])+sign*4800.*L
    top=-85.15 if tile==14 else -72.42
    origin=np.array(world['tiles'][tile]['center'])
    rings=np.vstack((v[first*2:first*2+72],v[len(source):]))[:,:3].reshape(-1,64,3)+origin
    shifted=rings.copy()
    shifted[:,:,:2]=(rings[:,:,:2]-axis)@axes
    shifted[:,:,2]-=top
    mid=shifted.mean(1)
    radius=np.linalg.norm(shifted-mid[:,None,:],axis=2)
    # Select by measured position to avoid relying on a specific elbow tessellation.
    left,right=[shifted[np.argmin(np.linalg.norm(mid-[0.,y,110.],axis=1))] for y in (-371.,371.)]
    bar=shifted[np.argmin(np.linalg.norm(mid-[0.,0.,249.],axis=1))]
    clear=right[:,1].min()-left[:,1].max()
    height=bar[:,2].min()
    check(abs(clear-732.)<.002 and abs(height-244.)<.002,'goal opening')
    # Both annular end sections measure the actual tube gauge.
    actual=[]
    for side in (-371.,371.):
        where=np.linalg.norm(mid-[0.,side,-40.],axis=1)<.002
        r=radius[where]
        check(len(r)==4 and abs(r.min()-4.65)<.002 and abs(r.max()-5.)<.002,'wall thickness')
        actual.extend(r.mean(1))
    gauge=10.*np.ptp(actual)
    radial=np.linalg.norm(left-left.mean(0),axis=1)
    mid_edge=np.linalg.norm((left+np.roll(left,1,0))*.5-left.mean(0),axis=1)
    sagitta=max(abs(mid_edge-5.).max(),abs(radial-5.).max())*10.
    check(sagitta<.07,'faceting')
    marks=[]
    if pitch:
        _,vertices,indices=next(s for s in parts(pitch) if s[0]==1)
        tri=vertices[indices]+np.array(world['tiles'][66]['center'])*.01
        for width in (-371.,0.,371.):
            p=(axis+axes[:,1]*width)*.01
            circle=2.*np.pi*np.arange(64)/64.
            sample=np.vstack((p,p+.0706*np.c_[np.cos(circle),np.sin(circle)]))
            delta=1000.*(heights(tri,sample)-top*.01)
            check(np.isfinite(delta).all() and abs(delta).max()<1.,'height at sleeve')
            marks.append([tile,width,*p,delta.min(),delta.max()])
    print(tile,'min dot',alignment.min(),'opening',clear,height,'wall',gauge,'mm','sagitta',sagitta,
          'mm','edges',edges,'tested pairs',pairs,'volumes cm3',np.round(vol,2))
    result=[tile,first,old_w,old_h,len(np.unique(frame)),len(frame),len(v)-len(source),len(f)-len(index),
            (output/path).stat().st_size-original.stat().st_size,clear,height,gauge,sagitta,
            area.min()*50.,alignment.min(),edges,pairs,*vol]
    return result,marks


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out',type=Path)
    cli.add_argument('--pitch',type=Path)
    opt=cli.parse_args()
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    summary=[]
    supports=[]
    for tile in (14,66):
        row,marks=dimensions(tile,opt.pitch,world,opt.out)
        summary.append(row)
        supports.extend(marks)
    write(opt.out/'GoalProfile.csv','tile first_face old_width_cm old_height_cm vertices triangles '
          'delta_vertices delta_triangles delta_bytes width_cm height_cm wall_mm sagitta_mm '
          'min_area_mm2 min_normal_cos edges checked_pairs seal1_cm3 seal2_cm3 sleeve1_cm3 sleeve2_cm3 tube_cm3',
          summary)
    if supports:
        write(opt.out/'GoalGround.csv','tile across_cm x_m y_m ground_min_error_mm ground_max_error_mm',supports)


if __name__=='__main__':
    main()
