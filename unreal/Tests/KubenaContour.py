"""Консервативная граница одной MI167 из измерений MI78. Метры UE.
Из unreal/ после экспорта NorthEnd —
python3 -B Tests/KubenaContour.py --end Saved/NorthEnd --out Saved/RootWater/Contour
Данные города © участники OpenStreetMap, ODbL 1.0.
"""
from collections import defaultdict
import json

import numpy as np
from scipy.spatial import Delaunay

from NorthPlants import DATA,check
from RootWater import configure,files,geometry167,segments,shore


def cross(a,b):
    return a[...,0]*b[...,1]-a[...,1]*b[...,0]


def area(p):
    return .5*cross(p,np.roll(p,-1,axis=0)).sum()


def chain(edge):
    table=defaultdict(list)
    for a,b in edge.round(5):
        table[tuple(a)].append(tuple(b))
        table[tuple(b)].append(tuple(a))
    end=sorted(k for k,v in table.items() if len(v)==1)
    check(len(end)==4 and all(k[0]==-1990. for k in end),'Kubena mouths')
    for x,y in zip(end[::2],end[1::2]):
        table[x].append(y)
        table[y].append(x)
    check(all(len(a)==2 for a in table.values()),'branch')
    ring=[end[0]]
    while True:
        n=next(m for m in table[ring[-1]] if len(ring)==1 or m!=ring[-2])
        if n==ring[0]:break
        check(n not in ring,'closed path')
        ring.append(n)
    check(len(ring)==len(table),'islands')
    p=np.array(ring)
    return p if area(p)>0. else p[::-1]


def outline(p,eps):
    def reduce(v):
        d=v[-1]-v[0]
        s=(v-v[0])@d/(d@d)
        e=np.linalg.norm(v-v[0]-np.clip(s,0.,1.)[:,None]*d,axis=1)
        i=e.argmax()
        return [v[0]] if e[i]<=eps else reduce(v[:i+1])+reduce(v[i:])
    pivot=np.linalg.norm(p-p[0],axis=1).argmax()
    v=np.array(reduce(p[:pivot+1])+reduce(np.vstack((p[pivot:],p[:1]))))
    d=np.roll(v,-1,axis=0)-v
    n=(d/np.linalg.norm(d,axis=1)[:,None])[:,::-1]*[1.,-1.]
    prior=np.roll(n,1,axis=0)
    v+=((eps+.05)/(1.+(n*prior).sum(1)))[:,None]*(n+prior)
    v[:,0]=np.maximum(v[:,0],-1990.)
    return v.round(2)


def intersects(a,b):
    def side(e,f):
        v=cross((e[:,1]-e[:,0])[:,None,None],f[None]-e[:,None,:1])
        return v[:,:,0]*v[:,:,1]<-1.e-11
    return side(a,b)&side(b,a).T


def triangulate(p):
    # The bank is also a Delaunay constraint for this export. Reject any new
    # input where filtering by centroid does not recover every boundary edge.
    faces=Delaunay(np.rint(p*100.)).simplices
    faces=faces[shore(p[faces].mean(1),np.vstack((p,p[0])))<0.]
    check(len(faces)==len(p)-2,'changed water triangulation')
    ab=np.vstack([faces[:,[i,(i+1)%3]] for i in range(3)])
    edges,n=np.unique(np.sort(ab,axis=1),axis=0,return_counts=True)
    border=edges[n==1]
    step=border[:,1]-border[:,0]
    check(len(border)==len(p) and ((step==1)|(step==len(p)-1)).all(),'missing bank edge')
    # UE front face. Sort from the smallest index for stable generated headers.
    return np.asarray(sorted(tuple(np.roll(row,-int(row.argmin()))) for row in faces[:,::-1]))


def build(p,eps):
    q=outline(p,eps)
    ring=np.vstack((q,q[0]))
    edges=segments(ring)
    check(not intersects(edges,edges).any(),'non-simple outline')
    # All original vertices inside (the x=-1990 tile boundary is coincident).
    check(shore(p[p[:,0]>-1990.],ring).max()<-.0001,'missed vertex')
    check(not intersects(edges,segments(np.vstack((p,p[0])))).any(),'crossing')
    tri=triangulate(q)
    a,b,c=np.moveaxis(q[tri],1,0)
    det=cross(c-a,b-a)
    check((det>1.e-6).all() and abs(area(q)-.5*det.sum())<1.e-6,'winding')
    print(f'{eps:.2f} m simplification, {len(q)} vertices, {len(tri)} tris, {area(q):.2f} m², excess {area(q)-area(p):.2f} m², min area {.5*det.min():.2f}')
    return q,tri


def output(folder,q,tri,c):
    xy=np.rint((q-c)*100.).astype(int)
    f=folder/'P35KubenaOutline.h'
    with f.open('w',encoding='utf8',newline='\n') as out:
        out.write('// KubenaContour.py. MI78, сантиметры UE от центра detail_73.\n'
                  '// © участники OpenStreetMap, ODbL 1.0.\n#pragma once\n#include <cstdint>\n'
                  'namespace PosadkaBake::Kubena\n{\ninline constexpr int Outline[][2]={\n')
        def table(data):
            items=['{'+','.join(map(str,row))+'}' for row in data]
            for i in range(0,len(items),6):
                out.write('    '+','.join(items[i:i+6])+',\n')
        table(xy)
        out.write('};\ninline constexpr uint32_t Triangles[][3]={\n')
        table(tri)
        out.write('};\n}\n')


def main():
    opt=configure()
    check(opt.end,'pass --end')
    scene=list(files(opt,json.loads((DATA/'runtime/world.json').read_bytes())))
    water,_,edge,box=geometry167(scene)
    p=chain(edge)
    print('MI78 contour',len(p),area(p))
    q,tri=build(p,.25)
    check(((q>=box.min(0))&(q<=box.max(0))).all(),'bounds')
    opt.out.mkdir(exist_ok=True,parents=True)
    output(opt.out,q,tri,water['detail_73'][1][:2])


if __name__=='__main__':
    main()
