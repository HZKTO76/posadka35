"""Sweep both ends of all 48 stamped sidewall chords against the CPU.
These are synthetic vertices in tyre space. No P35M, UE or game capture.
From unreal/ run python3 -B Tests/TyreSectors.py > sectors.csv
"""
from contextlib import ExitStack
import csv
import os
import sys

import numpy as np

from LandingTrace import SOURCE
from TyreDispatch import compile_body, contact_body, dispatch, previous_sector
from TyreSurface import offset


def samples(flange,side):
    rings = [22.7,24.76,25.236,26.868]
    if flange<21.:
        rings = [19.7 if flange<20. else 20.728668,23.11,23.796,26.148]
    # Five points along each chord. Probe either side of every supporting
    # ring, staying away from the ambiguous one hundredth mm cutoff.
    index, t, radius, delta = (a.ravel() for a in np.meshgrid(
        np.arange(48),[.015,.25,.5,.75,.985],rings,[-.003,-.0003,0.,.0003,.003]))
    angle = index*np.pi/24.
    p = (radius+delta)*((1.-t)*np.exp(1j*angle)+t*np.exp(1j*(angle+np.pi/24.)))
    v = np.zeros((len(p),8),np.float32)
    v[:,0],v[:,1],v[:,2],v[:,6] = p.real,side*8.65,p.imag,-12.79
    return v


def run():
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('flange_cm side samples prior_mm unit_mm'.split())
    with ExitStack() as stack:
        body = contact_body(SOURCE)
        dxc = os.environ.get('DXC','dxc')
        shaders = [dispatch(stack,compile_body(dxc,text),8192) for text in (previous_sector(body),body)]
        for lip in (19.1,20.37,21.5,22.1,23.9):
            for side in (-1,1):
                v = samples(lip,side)
                p = v[:,:3].astype(float)
                # Fully released bead all around the barrel. The tear axis
                # stays at zero to isolate sector math from crease rotation.
                cpd = [0.,1.,0.,side,lip,side,0.,np.pi,*([0.]*19)]
                expected = p+offset(p,0.,1.,0.,side,lip,bead_shift=side,bead_arc=np.pi)
                peak = [10.*np.linalg.norm(s(v,cpd,[0.,0.,1.])-expected,axis=1).max()
                        for s in shaders]
                writer.writerow([lip,side,len(v),*peak])
                if not np.isfinite(peak).all() or peak[1]>.005:
                    raise ValueError(('stamp projection',lip,side,peak))


if __name__=='__main__':
    run()
