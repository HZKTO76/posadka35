"""Audit the Kch4 assembly after StreetLamps. Uses NumPy and SciPy, no UE.
Compares face records outside the three rebuilt sections and checks
the windings, vertex normals, UV areas, AABBs and triangle contacts.
Units in m. © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from pathlib import Path
from collections import Counter

import numpy as np
from scipy.spatial import cKDTree
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from StationRegression import classify, EPS
from StationSash import read, faces
from KharovskStation import check

COUNTS = {66:13268,71:24184,68:3264}


def extract(data):
    mi,v,f = data
    raw = np.frombuffer(v, '<f4').reshape(-1,9)[:,:8].astype(float)
    fs = np.asarray(faces(f))
    pos = raw[fs,:3]*.01
    # The footprint is clear of other scenery (KharovskLocomotive.py).
    inside = ((abs(pos[:,:,0]-76.3)<1.7)&(abs(pos[:,:,1]-72.4)<6)&
              (pos[:,:,2]>1.80)&(pos[:,:,2]<5.25)).all(1)
    keep = Counter(b''.join(v[k*36:k*36+36] for k in row) for row in fs[~inside])
    return keep, pos[inside], raw[fs[inside],3:6], raw[fs[inside],6:8]


def compare(root):
    before,after = (root/tag for tag in ('After','Mechanism'))
    check((before/'detail_18.p35').read_bytes()==(after/'detail_18.p35').read_bytes(), 'changed props')
    all_tris = []
    for old,new in zip(read(before/'city_18.p35'),read(after/'city_18.p35'),strict=True):
        mi = old[0]
        check(mi==new[0], 'material order')
        if mi not in COUNTS:
            check(old==new, ('changed unrelated section',mi))
            continue
        keep,tri,n,uv = extract(new)
        check(keep==extract(old)[0], ('changed outside the memorial',mi))
        check(len(tri)==COUNTS[mi], ('review profile budget',mi,len(tri)))
        normal = np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
        area = np.linalg.norm(normal,axis=1)
        check(area.min()>1.e-9, ('degenerate face',mi))
        check(np.max(abs(np.linalg.norm(n,axis=2)-1.))<1.e-5, ('non-unit normals',mi))
        dot = np.sum(normal[:,None,:]*n,axis=2)/area[:,None]
        check(dot.min()>.85, ('winding',mi,dot.min()))
        check(np.min(abs(np.linalg.det(uv[:,1:]-uv[:,:1])))>1.e-12, ('degenerate UV',mi))
        all_tris.append(tri)
        print('MI',mi,'triangles',len(tri),'min cosine',dot.min())
    check(len(all_tris)==len(COUNTS), 'missing section')
    return np.concatenate(all_tris)


def verify(tri):
    # Separate long rail/barrel triangles from the small fasteners to
    # avoid a global search radius determined by the largest triangle.
    lo,hi = tri.min(1),tri.max(1)
    center = (lo+hi)*.5
    radius = np.linalg.norm((hi-lo)*.5,axis=1)
    bucket = np.digitize(radius,[.03,.06,.12,.25,.5,1.,2.])
    candidates = touching = 0
    pairs = []
    for size in np.unique(bucket):
        ids = np.flatnonzero(bucket==size)
        tree = cKDTree(center[ids])
        limit = radius[ids].max()
        for start in range(0,len(tri),800):
            batch = np.arange(start,min(start+800,len(tri)))
            links = tree.query_ball_point(center[batch],radius[batch]+limit+EPS)
            a = np.repeat(batch,[len(ls) for ls in links])
            if not len(a):
                continue
            b = ids[np.concatenate([np.asarray(ls,int) for ls in links])]
            take = (a<b)&(lo[a]<=hi[b]+EPS).all(1)&(hi[a]>=lo[b]-EPS).all(1)
            if not take.any():
                continue
            a,b = a[take],b[take]
            hit,cut,overlap = classify(tri[a],tri[b])
            candidates += len(hit)
            touching += int(hit.sum())
            pairs.append((a[hit],b[hit]))
            check(not (cut|overlap).any(),('panel interference',a[cut|overlap][:4],b[cut|overlap][:4]))
    # The two bottom links on each side pass through their neighbours.
    # All other triangles should touch the main assembly via actual faces.
    left,right = np.hstack(pairs)
    graph = csr_matrix((np.ones(len(left)),(left,right)),shape=(len(tri),len(tri)))
    count,group = connected_components(graph,directed=False)
    sizes = np.bincount(group)
    check(count==5 and sorted(sizes)==[480]*4+[len(tri)-1920],('detached parts',sizes))
    anchors = []
    for k in np.flatnonzero(sizes==480):
        pivot = tri[group==k].mean((0,1))*1000.-[76300,72400,1801.3241]
        c,s = np.cos(3.131),np.sin(3.131)
        u,v,z = pivot@np.array([[-s,c,0],[-c,-s,0],[0,0,1.]])
        check(abs(u+4024)<.02 and abs(abs(v)-515)<.02,('chain',u,v))
        anchors.append((int(np.sign(v)),round(z,1)))
    check(sorted(anchors)==[(side,z) for side in [-1,1] for z in (388.1,482.1)],anchors)
    print('connected triangles',sizes.max(),'free chain links',anchors)
    print('faces',len(tri),'candidates',candidates,'touching',touching,'through 0, coplanar overlap 0')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path)
    verify(compare(cli.parse_args().root))
