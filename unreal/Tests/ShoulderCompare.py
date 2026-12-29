"""Compare two TYRE_CONTACT versions on the same cut tyres and Step poses.
Run from unreal/ with guard.csv from check_trail_wall.sh and the material
that produced the new_mm column of Docs/Handoff/RimTravel/Footprint.csv:

python3 -B Tests/ShoulderCompare.py CUTS GUARD.csv BEFORE.py OUT

Shoulder.csv gives positive penetration in mm (zero when clear) on every
tick. Area in cm² is the union of projections deeper than 2 mm, sampled
at 0.125 mm only during full compression. Empty cells are unmeasured.
Use SplitFootprintView.py on OUT to inspect both tyres at tick 44.
"""
import argparse
from contextlib import ExitStack
import csv
from itertools import product
import os
from pathlib import Path

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, plane, read, shape
from TreadArea import projected_area
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


BASELINE = Path('Docs/Handoff/RimTravel/Footprint.csv')
ROADS = ((0.,0.),(.03,-.02),(-.027,.031))
MODELS = (3,17)
NAMES = ('before','after')


def baseline(frames):
    with BASELINE.open() as fp:
        steps = [r for r in csv.DictReader(fp) if r['kind']=='step']
    previous = {tuple(float(r[k]) for k in KEY):float(r['new_mm']) for r in steps}
    expected = {(m,s,w,g,c,t) for m,s,w,(g,c),t in
                product(MODELS,(-1,1),(0,1),ROADS,range(1,57))}
    if len(steps)!=len(expected) or previous.keys()!=expected or frames.keys()!=expected:
        raise ValueError('incomplete or duplicated Step series')
    return previous


def road_space(xyz, row):
    # Undo nonuniform tyre scaling on the plane normal before building
    # an orthonormal basis. The projected grid has physical lengths.
    scale = dims(row)
    up = plane(row)/scale
    axis = np.array([up[2],0.,-up[0]])
    axis /= np.linalg.norm(axis)
    basis = np.stack((axis,np.cross(up,axis),up))
    if not np.allclose(basis@basis.T,np.eye(3),atol=1.e-6):
        raise ValueError('invalid road basis')
    return (xyz*scale)@basis.T + [0.,0.,row['height']]


def compare(key, row, old_low, mesh, shaders, out):
    model,side,wet,grade,cross,tick = key
    v,f,used,ref,bead = mesh
    scale = dims(row)
    before,after = [shape(v,row,shader) for shader in shaders]
    low = [10.*(q[used]@plane(row)+row['height']).min() for q in (before,after)]
    if not np.isfinite([*low,old_low]).all() or abs(low[0]-old_low)>.002:
        raise ValueError(('reference mismatch',key,low[0],old_low))
    if low[0]<0. and low[1]>.001:
        raise ValueError(('lost contact',key,low))
    face = normals(after*scale,f)
    if ((face*ref).sum(1)<=0.).any():
        raise ValueError(('turned or collapsed face',key))
    if not np.array_equal(before[:,1],after[:,1]) or not np.array_equal(before[bead],after[bead]):
        raise ValueError(('axial or bead displacement',key))
    if not row['weight'] and 10.*np.linalg.norm((after-before)*scale,axis=1).max()>.001:
        raise ValueError(('unloaded displacement',key))
    result = dict(zip(KEY,(int(model),int(side),int(wet),grade,cross,int(tick))))
    result.update(before_mm=max(0.,-low[0]),after_mm=max(0.,-low[1]))
    full = abs(row['drop']-8.63)<1.e-6
    if full!=(tick>=44) or (full and row['weight']<=0.):
        raise ValueError(('unexpected full compression',key))
    if full:
        for name,xyz,z in zip(NAMES,(before,after),low):
            points = road_space(xyz,row)
            result[name+'_cm2'] = projected_area(points,f,2.,.125)
            if side==1 and not wet and not grade and not cross and tick==44:
                np.savez(out/f'{model}-{name}.npz',xyz=points,faces=f,low=z,tick=tick)
    return result


def check(rows):
    for unit,tolerance in (('mm',.001),('cm2',.01)):
        a,b = (name+'_'+unit for name in NAMES)
        for model in MODELS:
            group = [r for r in rows if r['id']==model and a in r]
            peaks = [max(r[k] for r in group) for k in (a,b)]
            means = [np.mean([r[k] for r in group]) for k in (a,b)]
            print(model,len(group),unit,'peak',*peaks,'mean',*means)
            worst = max(group,key=lambda r:r[b]-r[a])
            if worst[b]-worst[a]>tolerance:
                raise ValueError(('regression',unit,worst))
            if peaks[1]>=peaks[0] or means[1]>=means[0]:
                raise ValueError(('no improvement',model,unit,peaks,means))


def run(cuts, guard, before, out):
    frames = read(guard)
    previous = baseline(frames)
    out.mkdir(parents=True,exist_ok=True)
    meshes = {}
    for model,side in product(MODELS,(-1,1)):
        v,f = load(cuts,model,side)
        row = frames[model,side,0,0.,0.,1]
        bead = np.hypot(v[:,0],v[:,2]) < row['flange']+.26
        meshes[model,side] = (v,f,np.unique(f),normals(v[:,:3]*dims(row),f),bead)
    # Produce paired inspection views first, then complete the time series.
    views = [(model,1,0,0.,0.,44) for model in MODELS]
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(os.getenv('DXC','dxc'),src),65536)
                   for src in (before,SOURCE)]
        rows = {key:compare(key,frames[key],previous[key],meshes[key[:2]],shaders,out)
                for key in views+[k for k in previous if k not in views]}
    with (out/'Shoulder.csv').open('w',newline='') as fp:
        writer = csv.DictWriter(fp,(*KEY,'before_mm','after_mm','before_cm2','after_cm2'),
                                lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows[key] for key in previous)
    check(rows.values())


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('cuts','guard','before','out'):
        cli.add_argument(key,type=Path)
    run(**vars(cli.parse_args()))
