"""Niva MT, left front wheel. Synthetic full turns around the measured landing pose.
From unreal/ with C++ BankCapture output and check_tyre_onset meshes:
python3 -B Tests/LugLanding.py "$onset" "$new/guard.csv" "$before" --dxc "$DXC" > "$new/Lugs.csv"

The first row uses the actual pose in guard.csv with the plane active in both versions.
Other rows keep its drop and sweep the wheel on a plane with prescribed tilt and depth.
Contact depth is the shader envelope in cm, not the depth of any one tread vertex.
"""
import argparse
import csv
from contextlib import ExitStack
from pathlib import Path
import sys

import numpy as np

from BankSurface import mesh, normals, tread_mask
from TyreDispatch import compile_contact, dispatch


def landing(path):
    with path.open() as source:
        row, = ({k:float(v) for k,v in r.items()} for r in csv.DictReader(source)
                if (r['id'],r['side'],r['wet'],r['hz'],r['tick'])==('17','-1','0','120','36')
                and float(r['grade']) < 0.)
    if not (.4 < row['depth'] < .43 and row['weight'] > .95 and row['shift']==0.):
        raise ValueError(('unexpected landing',row))
    return row


def poses(row,unloaded):
    if unloaded:
        yield 'air',-2.,0.,0.,720
        yield 'soft',.01,.975,0.,72
        yield 'light',.10,.975,0.,720
        yield 'early',.20,.975,0.,72
        yield 'landing',.41,.975,0.,72
        yield 'unseated',.75,1.,-1.,72
        return
    yield 'guard36',row['depth'],row['weight'],0.,1
    for name,depth in [('light',.10),('early',.20),('touch',.30),('landing',.41),('loaded',.63)]:
        yield name,depth,.975,0.,720 if name=='landing' else 72
    yield 'unseated',.75,1.,-1.,72
    yield 'air',-2.,0.,0.,72


def sweep(out, row, path, shaders, unloaded=False):
    v,f = mesh(path)
    dims = np.array([row['scale'],row['width'],row['scale']])
    lugs = tread_mask(v,f,np.arange(len(v)))
    subset = f[lugs[f].all(axis=1)]
    ids,index = np.unique(subset,return_inverse=True)
    faces = index.reshape(-1,3)
    ref = normals(v[ids,:3]*dims,faces)
    if len(subset)!=19082 or np.linalg.norm(ref,axis=1).min()<=1.e-6:
        raise ValueError(('review MT tread topology',len(subset)))
    for label,depth,weight,shift,steps in poses(row,unloaded):
        counts = np.zeros((2,2),int)
        low = np.full(2,np.inf)
        increased = delta = 0
        angle = -.012
        for step in range(steps):
            if steps==1:
                up = np.array([row[k] for k in ('ux','uy','uz')])
                plane = np.array([row[k] for k in ('nx','ny','nz')])
                height = row['height']
            else:
                a = 2.*np.pi*step/steps
                up = np.array([np.sin(a)*np.cos(angle),-np.sin(angle),np.cos(a)*np.cos(angle)])
                plane = up*dims
                height = ((28.48-row['drop'])*np.hypot(plane[0],plane[2])+10.23*abs(plane[1])-depth)
            cpd = [row['drop'],1.,0.,-1.,row['flange'],shift,0.,np.pi if shift else 0.,
                   *([0.]*12),*plane,height,weight,1.,1.]
            whole = steps==1 or (unloaded and step==0)
            source = v if whole else v[ids]
            before,after = (shader(source,cpd,up) for shader in shaders)
            if whole:
                if not np.array_equal(before[~lugs],after[~lugs]):
                    raise ValueError('non-lug vertex moved')
                before,after = before[ids],after[ids]
            diff = np.linalg.norm((after-before)*dims,axis=1).max()*10.
            delta = max(delta,diff)
            turned = []
            for k,q in enumerate((before,after)):
                flips = (normals(q*dims,faces)*ref).sum(axis=1)<0.
                turned.append(flips)
                counts[k] += int(flips.any()),int(flips.sum())
                low[k] = min(low[k],10.*(q@plane+height).min())
            increased += int((turned[1]&~turned[0]).sum())
        out.writerow([label,steps,len(faces),round(depth*10.,6),weight,*counts.ravel(),
                      increased,*low,delta])
        sys.stdout.flush()
        if (increased or delta>.40 or low[1]<low[0]-.001 or counts[1,1] or
            (label in ('loaded','unseated') and delta!=0.) or
            (unloaded and label in ('early','landing') and delta!=0.) or
            (label in (('light','air') if unloaded else ('guard36','landing')) and not counts[0,1])):
            raise ValueError(('tread regression',label,counts,increased,delta,low))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('onset',type=Path)
    cli.add_argument('guard',type=Path)
    cli.add_argument('before',type=Path)
    cli.add_argument('--after',type=Path,default=Path('Content/Python/make_materials.py'))
    cli.add_argument('--dxc',default='dxc')
    cli.add_argument('--unloaded',action='store_true',help='compare the d2b691c material at release and first touch')
    args = cli.parse_args()
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('case phases faces depth_mm weight old_phases old_flips new_phases new_flips added old_low_mm new_low_mm delta_mm'.split())
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(args.dxc,path),65536) for path in (args.before,args.after)]
        sweep(writer,landing(args.guard),args.onset/'cut/stock_niva_trail_tyre_l.p35',shaders,args.unloaded)


if __name__=='__main__':
    main()
