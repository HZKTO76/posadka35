"""Drive TYRE_CONTACT from DentOnset.inl, matching sector bases unless --after is supplied.

Pipe Tests/DentOnset.py into this script. Input P35M cuts are from CordCut
at 0 radians and full separation with --heel on both Samara and Niva MT.
A second, synthetic MT sweep verifies unloading and repaired positions.
For an entire R13 or MT recovery use --r13-recovery or --recovery.
--reference compiles a complete baseline material for this second CSV.
The first CSV still isolates shoulder motion with a common compression.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys

import numpy as np

from LandingTrace import load
from RuptureRoll import SOURCE
from TyreDispatch import compile_contact, dispatch, shoulder_pair
from TyreFootprint import normals
from TornContact import seated, tread_mask
from TyreSurface import offset

# During the second loading of the unseated bead, the 3 mm boundary
# can run through a single thin face of the split.
HISTORICAL = (24, 25, 40, 80, 88, 160, 264)
TICKS = sorted((*HISTORICAL, 115, 130, 144))


def controls(shaders, v, side):
    # Like FreeLug, but compare the *same* MT geometry and CPD25=1
    # across the current change. No historical reference to lug design.
    for depth, weight, sag in [(-2.,0.,8.63),(.01,.975,8.63),(.1,.975,8.63),
                               (.65,.975,8.63),(-2.,0.,0.),(1.2,1.,8.63)]:
        for i in range(8):
            a = (i+.1)*np.pi/4.
            up = np.array([np.sin(a)*np.cos(.012),np.sin(.012),np.cos(a)*np.cos(.012)])
            plane = up*[11./9., 1., 11./9.]
            h = (28.48-sag)*np.hypot(plane[0],plane[2])+10.23*abs(plane[1])-depth
            cpd = [sag,float(sag>0.),0.,side,19.1,*([0.]*15),*plane,h,weight,1.,1.]
            before, after = [shader(v, cpd, up) for shader in shaders]
            if not np.array_equal(before, after):
                raise ValueError(('MT control changed', side, depth, i, abs(after-before).max()))


def contact(r, car, side):
    up = np.array([r['nx'],r['axis'],r['nz']])
    scale = np.array([r['scale'],r['width'],r['scale']])
    plane = up*scale
    if not np.allclose(plane, [r['px'],r['py'],r['pz']]) or r['trail']!=(car==17):
        raise ValueError(('unexpected tyre pose',car,side,r['tick']))
    cpd = [r['drop'],r['tear'],r['cut'],side,r['flange'],r['shift'],r['angle'],r['arc']]
    cpd += [r[k+str(i)] for i in range(4) for k in ('dent','site','span')]
    cpd += [*plane,r['height'],r['weight'],r['trail'],1.]
    return up, scale, plane, cpd


def check_trail(v, lugs, side, r, plane, scale, before, after):
    # Preserve bitwise comparison on the upright tyre, intact side and
    # separate lug rows. The CPU comparison below covers both tyres.
    protected = lugs | (side*v[:,1] <= 7.)
    if 10.23*abs(plane[1]) <= .2 or not r['weight']:
        protected = np.ones(len(v),bool)
    if not np.array_equal(before[protected],after[protected]):
        raise ValueError(('unaffected MT vertices changed',side,r['tick']))


def cpu_error(v, lugs, side, r, plane, scale, after):
    # Include all four rim dents and the same rotation of the contact
    # plane as Step. Only the stamped R13 uses the free-wall profile.
    p = v[:,:3]
    road = lugs is None
    down = -plane[[0,2]]/np.linalg.norm(plane[[0,2]])
    folds = [tuple(r[k+str(i)] for k in ('dent','site','span')) for i in range(4) if r['dent'+str(i)]]
    q = p+offset(p,r['drop'],r['tear'],r['cut'],side,r['flange'],down,True,
                 r['shift'],r['angle'],r['arc'],rim_folds=folds,heel=True,road_tread=road)
    expected = seated(p,q,plane,r['height'],r['drop'],r['flange'],side,r['weight'],
                      lugs=lugs,heel=True,samara=road,tear=r['tear'])
    error = 10.*np.linalg.norm((after-expected)*scale,axis=1).max()
    if not np.isfinite(error) or error>.1:
        raise ValueError(('CPU mismatch',r['id'],side,r['tick'],error))
    return error


def recovery(cuts, poses, shader, file, car=17, baseline=None):
    """Check each Step after the 80 mm impact, including partial unseating."""
    writer = csv.writer(file,lineterminator='\n')
    fields = 'id side wet camber tick turns lowest_mm face'
    if baseline is not None:
        fields += ' before_turns before_mm before_face'
    writer.writerow(fields.split())
    for side in (1,-1):
        v,f = load(cuts,car,side)
        for wet in (0,1):
            for camber in (0,10,20):
                for tick in range(24,265):
                    key = (car,side,wet,camber,tick)
                    r = poses.pop(key)
                    up,scale,plane,cpd = contact(r,car,side)
                    q = shader(v,cpd,up)
                    ref = normals(v[:,:3]*scale,f)
                    n = normals(q*scale,f)
                    low = 10.*(q@plane+r['height']).min()
                    bad = np.flatnonzero((ref*n).sum(1)<=0.)
                    values = [*key,len(bad),low,int(bad[0]) if len(bad) else -1]
                    if baseline is not None:
                        a = baseline(v,cpd,up)
                        old = np.flatnonzero((ref*normals(a*scale,f)).sum(1)<=0.)
                        old_low = 10.*(a@plane+r['height']).min()
                        if not np.isfinite(a).all() or low<old_low-.001 or (old_low<0. and low>.001):
                            raise ValueError(('recovery contact regression',key,old_low,low))
                        values.extend((len(old),old_low,int(old[0]) if len(old) else -1))
                    writer.writerow(values)
                    if len(bad) or not np.isfinite(q).all() or low< -4.71:
                        raise ValueError(('tyre recovery',key,bad,low))
    if poses:
        raise ValueError('unexpected recovery series')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('cut', type=Path)
    cli.add_argument('before', type=Path)
    mode = cli.add_mutually_exclusive_group()
    mode.add_argument('--recovery',type=Path,help='also write the complete MT recovery trace')
    mode.add_argument('--after',type=Path,help='replay a historical road-only change with exact MT controls')
    mode.add_argument('--r13-recovery', type=Path, help='write the complete R13 recovery trace instead of MT')
    cli.add_argument('--reference', type=Path, help='unmodified material for before/after recovery columns')
    args = cli.parse_args()
    track_car = 3 if args.r13_recovery else 17
    trace = args.r13_recovery or args.recovery
    if args.reference and trace is None:
        cli.error('--reference requires --recovery or --r13-recovery')
    ticks = HISTORICAL if args.after is not None else TICKS
    poses, full = {}, {}
    for raw in csv.DictReader(sys.stdin):
        r = {k:float(x) for k, x in raw.items()}
        track = trace is not None and r['id']==track_car and r['tick']>=24
        if r['hit'] != 24 or (r['tick'] not in ticks and not track):
            continue
        key = tuple(int(r[k]) for k in ('id','side','wet','camber','tick'))
        if key in poses or key in full or r['rise_mm'] != 80. or r['tear']!=1. or r['cut']!=0.:
            raise ValueError(('unexpected dent input', key))
        if track:
            full[key] = r
        if r['tick'] in ticks:
            poses[key] = r
    peak = {}
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('id side wet camber tick pressure drop_cm dent_cm weight before_mm after_mm max_motion_mm turns_before turns_after added'.split())
    with ExitStack() as stack:
        dxc = os.environ.get('DXC','dxc')
        if args.after is None:
            shaders = shoulder_pair(stack,dxc,args.before,SOURCE)
        else:
            shaders = [dispatch(stack,compile_contact(dxc,path),65536) for path in (args.before,args.after)]
        for car in (3,17):
            for side in (-1,1):
                v, f = load(args.cut, car, side)
                lugs = None
                if car == 17:
                    controls(shaders, v, side)
                    lugs = tread_mask(v,f,np.arange(len(v)))
                for wet in (0,1):
                    for camber in (0,10,20):
                        for tick in ticks:
                            key = car,side,wet,camber,tick
                            r = poses.pop(key)
                            up, scale, plane, cpd = contact(r, car, side)
                            a,b = [shader(v,cpd,up) for shader in shaders]
                            ref = normals(v[:,:3]*scale,f)
                            def turns(points):
                                return (ref*normals(points*scale,f)).sum(1)<0.
                            old, new = turns(a), turns(b)
                            low = [10.*(q@plane+r['height']).min() for q in (a,b)]
                            motion = 10.*np.linalg.norm((a-b)*scale, axis=1).max()
                            added = (new & ~old).sum()
                            out.writerow([*key,r['air'],r['drop'],r['dent0'],r['weight'],*low,motion,
                                          old.sum(),new.sum(),added])
                            if car==17 and args.after is None:
                                check_trail(v,lugs,side,r,plane,scale,a,b)
                            if args.after is None:
                                error = cpu_error(v,lugs,side,r,plane,scale,b)
                                peak[car] = max(error,peak.get(car,0.))
                            strict = args.after is not None
                            if (not strict and new.any()) or added or low[1] < low[0]-.001 or low[1]<-4.71 or (car==17 and motion>(0. if strict else .08)):
                                raise ValueError(('contact regression',key,low,added,motion))
        for car,error in peak.items():
            print(f'{car} max CPU error {error:.7f} mm',file=sys.stderr)
        if trace is not None:
            baseline = dispatch(stack,compile_contact(dxc,args.reference),65536) if args.reference else None
            with trace.open('w',newline='') as file:
                recovery(args.cut,full,shaders[1],file,track_car,baseline)
    if poses:
        raise ValueError('unexpected series')


if __name__ == '__main__':
    main()
