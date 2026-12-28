"""Check the P35M exported by NorthPavement, including the city_95 terrain.
python -B Tests/NorthSurface.py Saved/North Saved/North/NorthPlants
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import subprocess
import numpy as np

from CityLinks import interval, merged
from KharovskReference import DATA
from StationSash import read


def check(ok, what):
    if not ok:
        raise ValueError(what)


def parts(file, world):
    center, = [t['center'] for t in world['tiles'] if t['mesh']==file.stem]
    for mat, vs, fs in read(file):
        raw = np.frombuffer(vs, '<f4').reshape(-1, 9)
        yield mat, (raw[:,:3]+center)*.01, raw, np.frombuffer(fs,'<u4').reshape(-1,3)


def gaps(points, edges, ground):
    """On a straight edge the extreme height differences occur at triangle cuts."""
    lo, hi = ground[:,:,:2].min(1), ground[:,:,:2].max(1)
    heights = []
    for i,j in edges:
        a,b = points[i],points[j]
        near = ((lo<=np.maximum(a,b)[:2]) & (hi>=np.minimum(a,b)[:2])).all(1)
        cuts = []
        for t in ground[near]:
            cut = interval(a,b,t)
            if cut:
                u,v,za,zb = cut
                cuts.append((u,v,0))
                heights.extend((a[2]+(b[2]-a[2])*u-za, a[2]+(b[2]-a[2])*v-zb))
        spans = merged(cuts,{0})
        check(len(spans)==1 and spans[0][0]<1e-6 and spans[0][1]>.999999,'missing ground')
    return 1000*np.array(heights)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('plants',type=Path)
    args = parser.parse_args()
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tiles = list(parts(args.folder/'After/city_96.p35', world))
    ground, = [p[f] for m,p,_,f in parts(DATA/'meshes/city_95.p35',world) if m==78]
    surface, gravel = tiles[0], tiles[-1]
    check((surface[0],gravel[0])==(63,75),'unexpected materials')
    ref = next(parts(args.folder/'Before/city_96.p35',world))
    check(np.array_equal(surface[2][:80].view('u1'),ref[2][:80].view('u1')) and
          np.array_equal(surface[3][:64],ref[3][:64]),'changed approach')
    # Coordinate keys also detect unwelded boundaries across material sections.
    ids, records, edges = {}, {}, defaultdict(list)
    for mat,p,raw,faces in (surface,gravel):
        faces = faces[64:] if mat==63 else faces
        for face in faces:
            for k in face:
                key = tuple(p[k])
                index = ids.setdefault(key,len(ids))
                row = raw[k].tobytes()
                check(records.setdefault(index,row)==row,'UV, colour or normal mismatch')
            tri = [ids[tuple(p[k])] for k in face]
            for i,j in zip(tri,tri[1:]+tri[:1]):
                edges[min(i,j),max(i,j)].append((i,j,mat))
        used = np.unique(faces)
        check(np.max(np.abs(raw[used,6:8]+.31*p[used,1::-1]-(0.,1.)))<.00003,'UV drift')
        check(np.max(abs(np.linalg.norm(raw[used,3:6],axis=1)-1))<1e-5,'normal length')
        a,b,c = p[faces].transpose(1,0,2)
        normal = np.cross(c-a,b-a)
        check((normal[:,2]>.001).all(),'flipped or collapsed triangle')
        z = normal[:,2]/np.linalg.norm(normal,axis=1)
        print(f'MI{mat} faces {len(faces)}, minimum face normal Z {z.min():.6f}')
        check(z.min()>(.97 if mat==63 else .86),'steep triangle')
    points = np.array(list(ids))
    ends = set()
    for row in ([22,23,25,27,29],[30,31,34,36,38]):
        cross = [ids[tuple(surface[1][k])] for k in row]
        ends.update(tuple(sorted(pair)) for pair in zip(cross,cross[1:]))
    border, seam, road = set(),set(),set()
    for edge,uses in edges.items():
        if len(uses)==1:
            border.add(edge)
        else:
            check(len(uses)==2 and uses[0][:2]==uses[1][1::-1],'non-manifold pavement')
            if uses[0][2]!=uses[1][2]:
                seam.add(edge)
        if any(use[2]==63 for use in uses):
            road.add(edge)
    check(len(border)==152 and ends<=border and len(seam)==144,'broken border')
    print(f'Vertices {len(ids)}, paired edges {len(edges)-len(border)}, asphalt-gravel seams {len(seam)}')
    for name,group in (('asphalt',road),('verge',border-ends)):
        dz = gaps(points,sorted(group),ground)
        print(f'{name} edges {len(group)}, terrain offset mm [{dz.min():.4f}, {dz.max():.4f}]')
        check(dz.min()>30 if name=='asphalt' else dz.max()<.2,'terrain seam')
    # Repeat the 105 engine smoke-test rays on triangles in world space.
    axis = np.array([line.split() for line in subprocess.check_output(
        [str(args.plants.resolve())],input='',text=True).splitlines()[:3401]],float)
    tangent = np.gradient(axis,axis=0)
    tangent /= np.linalg.norm(tangent,axis=1)[:,None]
    t = surface[1][surface[3]]
    heights = []
    for center,d in zip(axis[::100],tangent[::100]):
        for shift in (-1.6,0.,1.6):
            p = center + shift*d[::-1]*(1.,-1.)
            near = t[((t[:,:,:2].min(1)<=p)&(t[:,:,:2].max(1)>=p)).all(1)]
            hits = [c[2] for face in near if (c:=interval(p,p,face))]
            check(hits and max(hits)-min(hits)<.00001,'overlapping edges or hole')
            heights.append(max(hits))
    check(len(heights)==105 and min(heights)>=.98 and max(heights)<=1.39,'trace heights')
    print(f'Smoke rays {len(heights)}, pavement Z m [{min(heights):.6f}, {max(heights):.6f}]')


if __name__=='__main__':
    main()
