"""Compare the same Step ticks before and after the rim and tyre presentation change.
Use guard.csv from each BankCapture and two make_materials.py files. Units in mm.
Landing poses come from C++, meshes from P35M, offsets from DXC/Vulkan, no Chaos.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import numpy as np
from BankSurface import PROFILES, mesh, normals, tread_mask
from TyreDispatch import compile_contact, dispatch

KEY=('id','side','wet','grade','cross','tick')
SOURCE=Path('Content/Python/make_materials.py')


def read(file):
    with file.open() as src:
        data=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(src)]
    keyed={tuple(r[k] for k in KEY):r for r in data if r['hz']==120}
    if len(data)!=2352 or len(keyed)!=1344:
        raise ValueError('incomplete suspension trace')
    counts={120:0,60:0,30:0}
    for r in data:
        counts[r['hz']]+=1
        a=keyed[tuple(r[k] for k in KEY)]
        if r['tick']%(120/r['hz']) or any(r[k]!=a[k] for k in r if k!='hz'):
            raise ValueError(('inconsistent replay',r))
    if counts!={120:1344,60:672,30:336}:
        raise ValueError(counts)
    return keyed


def shape(v,r,shader):
    up=np.array([r[k] for k in ('ux','uy','uz')])
    cpd=[r['drop'],1.,0.,r['side'],r['flange'],r['shift'],r['angle'],r['arc'],
         *([0.]*12),*[r[k] for k in ('c20','c21','c22','c23','weight')],float(r['id']==17),1.]
    if 'rebound' in r:
        cpd.append(r['rebound'])
    return shader(v,cpd,up)


def dims(r):
    return np.array([r['scale'],r['width'],r['scale']])


def plane(r):
    return np.array([r['nx'],r['ny'],r['nz']])


def load(cuts,model,side):
    return mesh(cuts/f"stock_{PROFILES[model]}_tyre_{'r' if side>0 else 'l'}.p35")


def run(cuts,base,after,out,before_material,dxc):
    a,b=read(base/'guard.csv'),read(after/'guard.csv')
    if a.keys()!=b.keys():
        raise ValueError('different frames')
    change={'height','weight','rays','x','y','z','c20','c21','c22','c23','probes'}
    for key in a:
        r,s=a[key],b[key]
        if any(s[k]!=r[k] for k in r.keys()-change) or (s['support']>=0 and any(r[k]!=s[k] for k in r)):
            raise ValueError(('unexpected pose change',key))
    with ExitStack() as stack:
        old,new=[dispatch(stack,compile_contact(dxc,path),65536) for path in (before_material,SOURCE)]
        f=stack.enter_context((out/'LandingTrace.csv').open('w'))
        log=csv.writer(f,lineterminator='\n')
        fields=(*KEY,'suspension','before_weight','after_weight','before_rim','after_rim','before_low',
                'after_low','before_turns','after_turns','before_area','after_area','lift','rays','probes')
        log.writerow(fields)
        stats=[]
        for model in (3,17):
            for side in (-1,1):
                v,faces=load(cuts,model,side)
                used=np.unique(faces)
                lugs=tread_mask(v,faces,np.arange(len(v))) if model==17 else np.zeros(len(v),bool)
                ref=normals(v[:,:3],faces)
                valid=np.linalg.norm(ref,axis=1)>1.e-6
                for key,r in a.items():
                    if key[:2]!=(model,side):
                        continue
                    s=b[key]
                    def sample(frame,shader):
                        q=shape(v,frame,shader)
                        scale=dims(frame)
                        normal=normals(q*scale,faces)
                        turned=valid&((normal*ref/scale).sum(1)<0.)
                        area=50.*np.linalg.norm(normal[turned],axis=1).max(initial=0.)
                        low=10.*(q[used]@plane(frame)+frame['height']).min()
                        return low,int(turned.sum()),area,q
                    lo,n,area,qa=sample(r,old)
                    hi,m,aperture,qb=sample(s,new)
                    rebound=s.get('rebound',0.)
                    if rebound and (s['weight'] or s['support']>=0. or hi<-.001 or m):
                        raise ValueError(('invalid airborne response',key,hi,m))
                    if not r['weight'] and not s['weight']:
                        # Isolate changes to the unloaded lugs at the same CPD27.
                        # Keep reporting the actual profile in the output below.
                        same=shape(v,dict(s,rebound=r.get('rebound',0.)),new) if rebound else qb
                        delta=10.*np.linalg.norm((same-qa)*dims(s),axis=1)
                        if not np.array_equal(qa[~lugs],same[~lugs]) or delta.max()>.40:
                            raise ValueError(('free casing changed',key,delta.max()))
                    row=(*key,int(s['support']>=0),r['weight'],s['weight'],
                         10.*(r['height']-s['reach']),10.*(s['height']-s['reach']),lo,hi,n,m,
                         area,aperture,10.*s['lift'],s['rays'],s['probes'])
                    if not np.isfinite(row).all() or (not rebound and hi<lo-.001) or row[10]<-1.e-6:
                        raise ValueError(('geometry regression',row))
                    log.writerow(row)
                    stats.append(dict(zip(fields,row)))
                f.flush()
    with (out/'LandingSummary.csv').open('w') as fp:
        writer=csv.writer(fp,lineterminator='\n')
        writer.writerow(('id','hz','state','poses','contacts','min_rim_mm','before_low_mm',
                         'after_low_mm','before_turns','after_turns','max_turn_mm2','lift_mm','extra_rays'))
        for m in (3,17):
            for hz in (120,60,30):
                for label in ('loaded','touchdown','clear'):
                    rows=[r for r in stats if r['id']==m and r['tick']%(120/hz)==0 and
                          ('loaded' if r['suspension'] else 'touchdown' if r['after_weight'] else 'clear')==label]
                    if not rows:
                        raise ValueError(('missing state',m,hz,label))
                    writer.writerow((m,hz,label,len(rows),sum(r['after_weight']>0 for r in rows),
                        min(r['after_rim'] for r in rows),min(r['before_low'] for r in rows),
                        min(r['after_low'] for r in rows),sum(r['before_turns'] for r in rows),
                        sum(r['after_turns'] for r in rows),max(r['after_area'] for r in rows),
                        max(r['lift'] for r in rows),sum(r['rays']+r['probes'] for r in rows if not r['suspension'])))
    print(len(stats),'unique ticks,',sum(r['after_weight']>0 and not r['suspension'] for r in stats),
          'first touches before suspension load')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('cuts','base','after','out','before_material'):
        parser.add_argument(name,type=Path)
    parser.add_argument('--dxc',default=os.environ.get('DXC','dxc'))
    args=parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    run(**vars(args))
