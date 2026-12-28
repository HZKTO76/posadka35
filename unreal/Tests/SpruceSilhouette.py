"""Compare orthographic spruce silhouettes from two P35M exports in unreal/.
Python 3, NumPy and Pillow. No engine, wind, texture compression or occlusion by other objects.
The MI62 coverage estimate samples bilinear source alpha at mip 0. Counts are diagnostic.
"""
import argparse
import csv
import itertools
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image


def read(path):
    buf = path.read_bytes()
    if struct.unpack_from('<4sII',buf)!=(b'P35M',1,2):
        raise ValueError('review section count in '+str(path))
    offset = 12
    for expected in (61,62):
        mi,n,m = struct.unpack_from('<III',buf,offset)
        offset += 12
        if mi!=expected or min(n,m)<3 or m%3:
            raise ValueError('review materials in '+str(path))
        v = np.frombuffer(buf,'<f4',9*n,offset).reshape(n,9)[:,:8].astype(float)
        offset += 36*n
        f = np.frombuffer(buf,'<u4',m,offset).reshape(-1,3)
        offset += 4*m
        if f.max()>=n or not np.isfinite(v).all() or abs(np.linalg.norm(v[:,3:6],axis=1)-1.).max()>.01:
            raise ValueError('invalid vertex, normal or index in '+str(path))
        yield v[:,:3]*.01,v[:,6:8],f
    if offset!=len(buf):
        raise ValueError('P35M length')


def sample(alpha,uv):
    h,w = alpha.shape
    raw = uv*[w,h]-.5
    ij = np.floor(raw).astype(np.int32)
    x,y = (raw-ij).T
    i,j = ij.T
    a,b = i%w,(i+1)%w
    c,d = j%h,(j+1)%h
    return ((1.-x)*alpha[c,a]+x*alpha[c,b])*(1.-y)+((1.-x)*alpha[d,a]+x*alpha[d,b])*y


def raster(layer,direction,shape,step,alpha=None,cut=.33):
    # All triangles covering the same projected cell contribute to its
    # multiplicity, even those hidden by a nearer needle or trunk.
    p,uv,f = layer
    h,w = shape
    xy = np.stack((p[:,:2]@direction,p[:,2]),axis=1)/step+[w*.5-.5,-.5]
    image = np.zeros(h*w,np.uint32)
    for start in range(0,len(f),128):
        tri = f[start:start+128]
        projected = xy[tri]
        lo = np.maximum(np.ceil(projected.min(1)).astype(int),0)
        hi = np.minimum(np.floor(projected.max(1)).astype(int),[w-1,h-1])
        size = np.maximum(hi-lo+1,0)
        counts = size.prod(1)
        if counts.sum()==0:
            continue
        ids = np.repeat(np.arange(len(counts)),counts)
        k = np.arange(len(ids))-(counts.cumsum()-counts)[ids]
        x = k%size[ids,0]+lo[ids,0]
        y = k//size[ids,0]+lo[ids,1]
        a = projected[:,0]
        u,v = (projected[:,1]-a).T,(projected[:,2]-a).T
        denom = u[0]*v[1]-u[1]*v[0]
        dx,dy = x-a[ids,0],y-a[ids,1]
        safe = np.where(abs(denom)>1.e-10,denom,1.)[ids]
        t = (dx*v[1,ids]-dy*v[0,ids])/safe
        r = (dy*u[0,ids]-dx*u[1,ids])/safe
        use = (abs(denom[ids])>1.e-10)&(t>=0.)&(r>=0.)&(r+t<=1.)
        cells = x[use]+y[use]*w
        if alpha is not None:
            mapped = uv[tri[ids[use]]]
            a0 = mapped[:,0]
            st = a0+t[use,None]*(mapped[:,1]-a0)+r[use,None]*(mapped[:,2]-a0)
            cells = cells[sample(alpha,st)>=cut*255.]
        np.add.at(image,cells,1)
    return image.reshape(h,w)


def outline(mask,step):
    rows = mask.any(1)
    r = np.flatnonzero(rows)
    if len(r)<10:
        raise ValueError('empty silhouette')
    lo = np.argmax(mask,axis=1)
    hi = mask.shape[1]-np.argmax(mask[:,::-1],axis=1)
    width = np.where(rows,hi-lo,0)*step
    # Height normalisation makes the shape score independent of overall scale.
    profile = np.interp(np.linspace(0,r[-1],101),np.arange(len(width)),width)
    return width,profile/np.quantile(profile,.98)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('before',type=Path)
    ap.add_argument('after',type=Path)
    ap.add_argument('out',type=Path)
    ap.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    ap.add_argument('--angles',type=int,default=8,help='0 to 180 degrees, opposite directions have identical coverage')
    ap.add_argument('--step',type=float,default=.025,help='metres per cell')
    ap.add_argument('--cut',type=float,default=.33)
    args = ap.parse_args()
    if not (2<=args.angles<=90 and .005<=args.step<=.1 and 0.<args.cut<1.):
        raise ValueError('review sampling parameters')
    rows = json.loads((args.data/'materials.json').read_bytes())
    leaf = rows[62]
    if leaf['type']!='Cutout' or leaf['opacity']!=1. or leaf.get('canopy'):
        raise ValueError('check MI62 settings')
    alpha = np.array(Image.open(args.data/'textures'/(leaf['base']+'.png')).getchannel('A'),float)
    args.out.mkdir(exist_ok=True,parents=True)
    step = args.step
    layers = {(i,model):list(read(folder/f'nature_{model}.p35'))
              for i,folder in enumerate((args.before,args.after)) for model in (8,9,10)}
    tallest = max(v[:,2].max() for ls in layers.values() for v,_,_ in ls)
    radius = max(np.linalg.norm(v[:,:2],axis=1).max() for ls in layers.values() for v,_,_ in ls)
    shape = int(np.ceil(tallest/step))+2,2*int(np.ceil(radius/step))+4
    angles = np.linspace(0.,np.pi,args.angles,endpoint=False)
    detail,summary = [],[]
    profiles = {}
    for key,(wood,needles) in layers.items():
        i,model = key
        poses = []
        profiles[key] = []
        for a in angles:
            d = np.array([np.cos(a),np.sin(a)])
            trunk = raster(wood,d,shape,step)
            leafs = raster(needles,d,shape,step,alpha,args.cut)
            crown = leafs>0
            solid = (trunk>0)|crown
            width,profile = outline(solid,step)
            live = np.flatnonzero(crown.any(1))
            z = (np.arange(shape[0])+.5)*step
            poses.append([step**2*solid.sum(),step**2*crown.sum(),step**2*crown[z<2.15].sum(),
                          live[0]*step,step*(1+live[-1]),width.max(),step**2*leafs.sum(),
                          float(leafs.sum())/crown.sum(),float(solid.sum())*step/width.sum()])
            detail.append([('before','after')[i],model,np.degrees(a),*poses[-1]])
            profiles[key].append(profile)
        mean = np.mean(poses,axis=0)
        summary.append([('before','after')[i],model,*mean])
        print(f'{("before","after")[i]} nature_{model} mean projected tree {mean[0]:.3f} m2, '
              f'below 2.15 m {mean[2]:.3f} m2 foliage, width {mean[5]:.3f} m, '
              f'mean leaf layers {mean[7]:.3f}, horizontal fill {mean[8]:.4f}')
    # Mean absolute difference of normalised width profiles. Larger means
    # more variation in outlines, not greater botanical accuracy.
    pairs = []
    for i in range(2):
        def avg(m):
            return np.mean(profiles[i,m],axis=0)
        for a,b in itertools.combinations((8,9,10),2):
            pairs.append([('before','after')[i],a,b,float(np.mean(abs(avg(a)-avg(b))))])
        print(('before','after')[i], 'mean profile difference',round(float(np.mean([r[-1] for r in pairs[-3:]])),5))
    cols = 'tree_m2 foliage_m2 low_foliage_m2 lowest_m top_m width_m leaf_sum_m2 leaf_layers horizontal_fill'
    for name,header,data in [('Views','stage model degrees '+cols,detail),
                             ('Summary','stage model '+cols,summary),
                             ('Profiles','stage model_a model_b difference',pairs)]:
        with (args.out/(name+'.csv')).open('w',newline='',encoding='utf-8') as stream:
            out = csv.writer(stream,lineterminator='\n')
            out.writerow(header.split())
            out.writerows(data)


if __name__=='__main__':
    main()
