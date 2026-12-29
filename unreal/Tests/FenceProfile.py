"""Check the original P35M axes, per-face frames and the precision needed for screws.
From unreal/ run python3 -B Tests/FenceProfile.py Saved/Fences after Tests/Fence.cpp.
The precision sweep rounds positions on a uniform grid. It does not run NaniteBuilder.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import argparse

import numpy as np

from NorthPlants import check, write
from StationSash import read


def section(path):
    (vb,ib), = [(v,i) for m,v,i in read(path) if m==79]
    return (np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float),
            np.frombuffer(vb,'u1').reshape(-1,36)[:,32:],
            np.frombuffer(ib,'<u4').reshape(-1,3))


def triangle_normals(p):
    return np.cross(p[:,2]-p[:,0],p[:,1]-p[:,0])


def quality(v,rgba,f):
    p = v[f,:3]
    n = triangle_normals(p)
    area2 = np.linalg.norm(n,axis=1)
    check(np.isfinite(v).all() and np.all(area2>1.e-6),'non-finite or collapsed geometry')
    cosine = np.einsum('ij,ikj->ik',n/area2[:,None],v[f,3:6])
    check(cosine.min()>.95,'backwards normal')
    uv = v[f,6:8]
    a,b = (uv[:,1:]-uv[:,:1]).transpose(1,0,2)
    det = a[:,0]*b[:,1]-a[:,1]*b[:,0]
    check(abs(det).min()>1.e-13,'unusable tangent frame')
    check(np.all(rgba[f,3]==rgba[f[:,0],3,None]),'mixed material tags')
    check(set(rgba[:,3])=={255,128,64,32},'material roles')
    check(np.all((v[rgba[:,3]!=255,7]>=.32)&(v[rgba[:,3]!=255,7]<=.53)),'frame V')
    return area2.min(),cosine.min(),abs(det).min()


def precision(name,v,f):
    ref = triangle_normals(v[f,:3])
    for bits in (3,4,5,6,7,8):
        for phase in (0.,.5):
            points = v[:,:3]*2**bits
            p = (np.rint(points+phase)-phase)/2**bits
            n = triangle_normals(p[f])
            flat = (np.linalg.norm(n,axis=1)<1.e-9)
            flip = (n*ref).sum(1)<0.
            diff = np.linalg.norm(p-v[:,:3],axis=1).max()*10.
            if bits==7:
                check(not flat.any() and not flip.any(),'review fence position precision')
            yield name,bits,phase,10./2**bits,diff,flat.sum(),flip.sum()


def details(name,source,v,rgba,f):
    # Each panel starts with 11 periods, 9 segments each, 2 outer and 2 inner triangles.
    ids = np.flatnonzero(rgba[:,3]==255).reshape(len(source),11,9,2,4)
    check(len(ids)==len(source),'panel count')
    for k,(quad,indices) in enumerate(zip(source,ids)):
        a,b,c,d=quad[:,:3]
        height = d[2]-a[2]
        axis = (b-a)[:2]
        width = np.linalg.norm(axis)
        normal = axis[::-1]*[-1.,1.]/width
        front,back = (v[indices[:,:,:,0],:3].transpose(2,0,1,3))
        mids = v[indices[:,:,:,1],:3].transpose(2,0,1,3)
        for top,bottom in ((front,back),mids):
            check(abs((top-bottom)[:,:,:2]@normal-.07).max()<.002,'sheet separation')
        profile = (front[:,:,:2]-a[:2])@normal
        check(np.allclose(profile.max(1),1.,atol=.002) and np.allclose(profile.min(1),-1.,atol=.002),
              'rib depth')
        corners = v[indices[:,:,0]]
        check(abs(corners[:,:,3,2]-corners[:,:,0,2]-height).max()<.003,'changed panel heights')
        check(np.max(abs(corners[:,:,0,7]-1.))<1.e-6 and
              np.max(abs(corners[:,:,2,7]))<1.e-6,'standing UV')
        u = corners[:,:,0,6].ravel()
        check(np.all(u[1:]>u[:-1]) and abs(u[0]+.5-corners[-1,-1,2,6])<.001,'panel repeat')
        # Front and inner surface follow the exact same sloping datum in Z.
        check(abs((front[:,:,:2]-a[:2])@(axis/width)*(b[2]-a[2])/width+a[2]-front[:,:,2]).max()<.002,
              'bottom alignment')
        yield name,k,width*.01,height*.01,(b[2]-a[2])*10.,profile.min()*10.,profile.max()*10.,u[0]


def main(folder):
    summary,panels,grid=[],[],[]
    for key,count in (('detail_15',57),('detail_34',26)):
        source,_,before=section(folder/'Before'/(key+'.p35'))
        v,rgba,f=section(folder/'After'/(key+'.p35'))
        check(source.shape==(count*4,8) and len(before)==2*count,'old fence')
        panels.extend(details(key,source.reshape(-1,4,8),v,rgba,f))
        grid.extend(precision(key,v,f))
        metrics=quality(v,rgba,f)
        tags=[np.count_nonzero(rgba[f[:,0],3]==role) for role in (255,128,64,32)]
        row=[key,count,len(source),len(v),len(before),len(f),len(v)*36+f.size*4,*tags,*metrics]
        print(*row)
        summary.append(row)
    write(folder/'Profiles.csv','mesh panel width_m height_m rise_mm front_min_mm front_max_mm u_offset',panels)
    write(folder/'Precision.csv','mesh bits offset step_mm max_error_mm collapsed reversed',grid)
    write(folder/'Cost.csv','mesh panels old_v new_v old_tri new_tri raw_bytes sheet_tri frame_tri head_tri '
          'seal_tri min_double_area_cm2 min_cosine min_abs_uv_det',summary)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    main(parser.parse_args().folder)
