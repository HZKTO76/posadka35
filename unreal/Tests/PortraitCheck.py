"""Check face geometry after a P35H v2 round trip. Run from unreal/ after Portrait.cpp."""
import argparse
import csv
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree
from StationRegression import classify

VERTEX=np.dtype([('p','<3f4'),('n','<3f4'),('t','<3f4'),('sign','<f4'),('uv','<2f4'),
                 ('rgba','4u1'),('joints','4u1'),('weights','4u1')])
KEY=np.dtype([('i','<u4'),('p','<3f4'),('n','<3f4')])


def check(value,message):
    if not value:raise ValueError(message)


def rig(path):
    parts=[]
    with path.open('rb') as file:
        check(struct.unpack('<4sII',file.read(12))==(b'P35H',2,7),'format')
        file.seek(24,1)
        for i in range(7):
            n,m,k=struct.unpack('<III',file.read(12))
            check(0<n<=160000 and 0<m<=12*n and m%3==0 and k<=n,'count')
            v=np.fromfile(file,VERTEX,n)
            faces=np.fromfile(file,'<i4',m).reshape(-1,3)
            keys=np.fromfile(file,KEY,k)
            check(len(faces)*3==m and faces.min()>=0 and faces.max()<n,'index')
            check(len(keys)==k and (not k or (np.all(np.diff(keys['i'].astype(int))>0) and
                                              keys['i'][-1]<n)),'blink')
            parts.append((v,faces,keys))
        check(file.tell()==path.stat().st_size,'length')
    return parts


def pose(part,s):
    v,faces,keys=part
    p=v['p'].astype(float)
    p[keys['i']]+=s*keys['p'].astype(float)
    return p[faces]*1000.


def cuts(a,b=None):
    # Exact triangle tests on box candidates. Distances are in mm here,
    # classify works in m with 0.02 mm tolerance.
    same=b is None
    if same:b=a
    def boxes(f):
        return f.min(1),f.max(1)
    lo,hi=boxes(a)
    lower,upper=(lo,hi) if same else boxes(b)
    def groups(bottom,top):
        sizes=np.ceil(np.log2(np.maximum((top-bottom).max(1)*.5,.125))).astype(int)
        for s in np.unique(sizes):
            ids=np.flatnonzero(sizes==s)
            yield ids,2.**s,cKDTree((bottom[ids]+top[ids])*.5)
    left=list(groups(lo,hi))
    right=left if same else list(groups(lower,upper))
    hits=[]
    for i,r,t in left:
        for j,s,u in right:
            if same and s<r:continue
            data=t.sparse_distance_matrix(u,r+s,p=np.inf,output_type='ndarray')
            x,y=i[data['i']],j[data['j']]
            keep=((lo[x]<=upper[y])&(lower[y]<=hi[x])).all(1)
            if same and s==r:keep&=x<y
            x,y=x[keep],y[keep]
            if same:
                # The two faces can share a vertex even across a UV seam.
                distinct=~(a[x,:,None]==a[y,None]).all(3).any((1,2))
                x,y=x[distinct],y[distinct]
            if not len(x):continue
            _,through,overlap=classify(a[x]*.001,b[y]*.001)
            bad=through|overlap
            hits.extend(zip(x[bad],y[bad]))
    return set(hits)


def area(mesh):
    return np.cross(mesh[:,1]-mesh[:,0],mesh[:,2]-mesh[:,0])


def compare(before,after,out):
    src,dst=map(rig,(before,after))
    for a,b in zip(src,dst):
        for key in ['uv','sign','joints','weights']:
            check(np.array_equal(a[0][key],b[0][key]),key)
    for n,part in enumerate((src[3],dst[3])):
        q=pose(part,0.)
        bad=np.linalg.norm(area(q),axis=1)<1.e-9
        check(bad.sum()==(112 if not n else 0),'eye poles')
        check(np.array_equal(part[1][~bad],dst[3][1]),'changed iris')
    rows=[]
    for s in np.linspace(0.,1.,9):
        old,new=pose(src[1],s),pose(dst[1],s)
        # Include neighbours on both sides of the full support of the correction.
        region=((old.min(1)<=[35,1644,204])&(old.max(1)>=[-35,1558,115])).all(1)
        a,b=old[region],new[region]
        wall=(a.min(1)[:,1]>1609)
        changed=(a!=b).any((1,2))
        n,m=area(a),area(b)
        ratio=np.linalg.norm(m,axis=1)/np.linalg.norm(n,axis=1)
        check((np.sum(n*m,axis=1)>0).all() and ratio.min()>.65 and ratio.max()<1.6,'face fold')
        intersections=[]
        for t in (a,b):
            contact=cuts(t)
            upper=sum(wall[i] and wall[j] for i,j in contact)
            intersections.append((contact,upper))
        x,y=intersections
        check(y[1]==0 and x[1]>=40 and not y[0]-x[0],'lining touches the outer cheek')
        teeth=pose(src[5],s)
        teeth=teeth[(teeth.max(1)[:,1]>1600)&(teeth.max(1)[:,2]>115)]
        tooth=[cuts(t[changed],teeth) for t in (a,b)]
        check(not tooth[1]-tooth[0],'new dental contact')
        rows.append([s,x[1],y[1],len(x[0])-x[1],len(y[0]),len(tooth[0]),len(tooth[1]),
                     ratio.min(),ratio.max(),np.linalg.norm(a-b,axis=2).max()])
        print('blink',s,'cheek',x[1],y[1],'lip pairs',len(x[0])-x[1],len(y[0]),'teeth',len(tooth[0]),len(tooth[1]),flush=True)
    with out.open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow('closed cheek_before cheek_after lip_before lip_after teeth_before teeth_after area_min area_max max_shift_mm'.split())
        w.writerows(rows)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for k in ('before','after','out'):cli.add_argument(k,type=Path)
    args=cli.parse_args()
    compare(args.before,args.after,args.out)
