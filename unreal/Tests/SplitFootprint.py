"""First eight Step ticks and a separate compression sweep on torn P35M tyres.
Use --rim-stop with the last material before short travel compression
(66aeff2) to replay the complete 56-tick sequence instead of the onset.
Run from unreal/ with guard.csv from check_trail_wall.sh, DXC and Vulkan.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, plane, read, shape
from SidewallRoll import spin
from TornContact import compression
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


def cases(frames, model, side, ticks=8):
    for key, row in frames.items():
        if key[:2]==(model,side) and key[-1]<=ticks:
            yield 'step',0,row
    # Change only the imposed compression, hub height and spin. These
    # samples exercise the fade into the metal seat, not extra Step ticks.
    base = frames[model,side,0,-.027,.031,6]
    for i,deg in enumerate(range(0,360,5)):
        row = spin(base,np.deg2rad(deg))
        drop = .14+8.49*i/71.
        height = base['height']+(base['drop']-drop)*np.linalg.norm(plane(base)[[0,2]])
        yield 'sweep',deg,dict(row,drop=drop,height=height,c23=height)


def controls(v, r, shaders):
    # Vary individual material inputs on the same loaded wheel. Include a
    # second cut facing the opposite way and a landing near the rim stop.
    def motion(changes):
        def compare(vertices, cpd, up):
            cpd += [0.]*(30-len(cpd))
            for slot,value in changes.items():
                cpd[slot] = value
            a,b = [shader(vertices,cpd,up) for shader in shaders]
            if cpd[26]:
                expected = compression(a,plane(r),cpd[23],cpd[0],cpd[4],cpd[24],max(cpd[1],cpd[28]),
                                       rest=vertices[:,:3],trail_side=cpd[3] if cpd[25] else 0.)
                error = 10.*np.linalg.norm((b-expected)*dims(r),axis=1).max()
                if not np.isfinite(error) or error>.001:
                    raise ValueError(('tear projection',changes,error))
            return 10.*np.linalg.norm((b-a)*dims(r),axis=1).max()
        return shape(v,r,compare)

    radial = np.linalg.norm(plane(r)[[0,2]])
    for off in ({0:0.}, {1:0.}, {1:.9}, {4:20.37}, {24:0.}, {26:0.},
                {0:9.10,23:18.98*radial}, {0:0.,1:0.,5:0.,24:0.,26:0.}):
        if motion(off)!=0.:
            raise ValueError(('inactive tread compression',off))
    bottomed = motion({0:8.63,23:19.45*radial})
    # The independent MT blocks do not all reach the target chord.
    # compare() above also checks every vertex against the CPU map.
    if not 2.<bottomed<=2.025*r['scale']+.001 or (r['id']==3 and abs(bottomed-2.025)>.01):
        raise ValueError(('bottomed tread',bottomed,r['scale']))
    peak = motion({})
    half = motion({1:.95})
    opposite = motion({1:.6,28:1.,29:np.pi})
    if peak<2.5 or not 0.<half<peak or opposite<2.5:
        raise ValueError(('tear blend',peak,half,opposite))


def check(cuts, frames, shaders, model, side, out, rim_stop=False):
    v,f = load(cuts,model,side)
    if not rim_stop:
        controls(v,frames[model,side,0,0.,0.,6],shaders)
    capture = 44 if rim_stop else 6
    p = v[:,:3]
    radius = np.hypot(p[:,0],p[:,2])
    ids = np.unique(f)
    for kind,deg,r in cases(frames,model,side,56 if rim_stop else 8):
        xyz = [shape(v,r,s) for s in shaders]
        a,b = xyz
        n = plane(r)
        scale = dims(r)
        depth = [10.*(q@n+r['height']) for q in xyz]
        lo,hi = [d[ids].min() for d in depth]
        ref = normals(p*scale,f)
        turns = []
        for q in xyz:
            face = normals(q*scale,f)
            if not np.isfinite(face).all() or np.linalg.norm(face,axis=1).min()<=0.:
                raise ValueError('collapsed face')
            turns.append((face*ref).sum(1)<0.)
        move = 10.*np.linalg.norm((b-a)*scale,axis=1)
        bead = radius<r['flange']+.26
        row = dict(zip(KEY,[r[k] for k in KEY]))
        row.update(kind=kind,spin_deg=deg,drop_cm=r['drop'],old_mm=lo,new_mm=hi,
                   moved_mm=move.max(),bead_mm=move[bead].max(),
                   old_turns=turns[0].sum(),new_turns=turns[1].sum(),
                   added=(turns[1]&~turns[0]).sum())
        if rim_stop:
            travel = 28.48-r['drop']-r['flange']
            row.update(travel_mm=10.*travel,weight=r['weight'],support_cm=r['support'])
            if (not r['weight'] or travel>=2.9) and move.max()>.001:
                raise ValueError(('unloaded or long travel',row))
            if kind=='step' and r['tick']==capture and not r['grade'] and move.max()<1.:
                raise ValueError(('missing short stroke',row))
        if (row['added'] or row['new_turns'] or row['bead_mm'] or
                not np.array_equal(a[:,1],b[:,1]) or (depth[1]-depth[0]).min()<-.001 or
                (lo<0. and hi>.001) or move.max()>3.*r['scale']+.001 or
                (not rim_stop and kind=='step' and hi-lo<2.5)):
            raise ValueError(row)
        if kind=='step' and side==1 and r['tick']==capture and not r['wet'] and not r['grade']:
            up = n/scale
            axis = np.array([up[2],0.,-up[0]])
            axis /= np.linalg.norm(axis)
            basis = np.stack((axis,np.cross(up,axis),up))
            for state,q,distance,low in zip(('before','after'),xyz,depth,(lo,hi)):
                points = (q*scale)@basis.T + [0.,0.,r['height']]
                if np.abs(points[:,2]*10.-distance).max()>.001:
                    raise ValueError('wrong inspection plane')
                np.savez(out/f'{model}-{state}.npz',xyz=points,faces=f,low=low,tick=capture)
        yield row


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('cuts','guard','before','out'):
        cli.add_argument(key,type=Path)
    cli.add_argument('--rim-stop',action='store_true',help='compare all Step ticks against 66aeff2')
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    frames = read(args.guard)
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(os.getenv('DXC','dxc'),src),65536)
                   for src in (args.before,SOURCE)]
        rows = [r for model in (3,17) for side in (-1,1)
                for r in check(args.cuts,frames,shaders,model,side,args.out,args.rim_stop)]
    with (args.out/'Footprint.csv').open('w') as fp:
        writer = csv.DictWriter(fp,fieldnames=list(rows[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    for model in (3,17):
        for kind,count in (('step',672 if args.rim_stop else 96),('sweep',144)):
            group = [r for r in rows if r['id']==model and r['kind']==kind]
            if len(group)!=count:
                raise ValueError((model,kind,len(group),count))
            print(model,kind,count,'minimum mm',min(r['old_mm'] for r in group),
                  min(r['new_mm'] for r in group),'turns',sum(r['new_turns'] for r in group))


if __name__=='__main__':
    main()
