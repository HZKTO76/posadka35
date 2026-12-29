"""Check the two material-space tears on a P35M wheel with the real TYRE_CONTACT.
Run from unreal/ with DXC, Vulkan, numpy and scipy. No UE scene or road plane.
"""
from contextlib import ExitStack
import csv
import json
import math
import os
from pathlib import Path
import sys

import numpy as np

from TyreDispatch import compile_contact, dispatch
from TyreSurface import mesh


def run(root, baseline):
    # Right front 2114. Fixed axle on the Reopen bench, half a turn in four steps.
    with (root/'after.csv').open() as src:
        rows = [r for r in csv.DictReader(src) if r['id']=='3' and r['corner']=='1' and
                float(r['phase_rad'])==.35 and float(r['rotation_deg'])==180. and
                r['hz']=='120' and float(r['second'])>0.]
    row, = rows
    angle = .70 + float(row['phase_rad'])
    spin = float(row['phase_rad']) + math.pi
    second = float(row['second_rad'])
    cpd = np.zeros(30)
    cpd[:5] = float(row['drop_cm']), float(row['tear']), angle, 1., 19.1
    cpd[26] = 1.
    cpd[28:] = float(row['second']), second
    assert abs(second-(angle-math.pi)) < 1.e-10 and row['pass']=='1'
    report = dict(spin=spin, cpd=cpd.tolist(), step=row)
    with ExitStack() as stack:
        old, new = [dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),p),65536)
                    for p in (baseline, Path('Content/Python/make_materials.py'))]
        for stage in ('before','after'):
            p = root/stage/'stock_samara_tyre_r.p35'
            v, f = mesh(p)
            tag = np.frombuffer(p.read_bytes(), np.uint8, count=len(v)*36, offset=24).reshape(-1,36)[:,35]
            used = np.unique(f)
            radial = np.hypot(v[:,0],v[:,2])
            axis = v[:,0]*math.cos(second)+v[:,2]*math.sin(second)
            sector = (axis >= .82*radial) & (v[:,1]>0)
            lips = [int(np.sum((tag[f[:,0]]==251) & (sector[f[:,0]]==s))) for s in [False,True]]
            cords = [int(np.sum((tag[f[:,0]]==250) & (sector[f[:,0]]==s))) for s in [False,True]]
            assert lips[0] and cords[0] and bool(lips[1])==bool(cords[1])==(stage=='after')
            peak = outside = old_delta = order_delta = 0.
            for k in range(72):
                a = spin+k*math.pi/36
                up = [-math.sin(a),0.,math.cos(a)]
                b = old(v,cpd[:28],up)
                single = new(v,cpd[:28],up)
                old_delta = max(old_delta, np.max(np.linalg.norm(single-b,axis=1))*10.)
                if stage=='before':
                    pos = b
                else:
                    pos = new(v,cpd,up)
                    # Isolate the two folds from global tyre compression.
                    free = cpd.copy()
                    free[0] = 0.
                    moved = np.linalg.norm(new(v,free,up)-new(v,free[:28],up),axis=1)*10.
                    peak = max(peak,moved[used].max())
                    outside = max(outside,moved[~sector].max())
                    # Same two holes, different order. Include a seated and
                    # a slipping bead on both signs of the transverse slope.
                    loaded = cpd.copy()
                    loaded[0] = 8.63
                    if k%2:
                        loaded[5:8] = [.81,.9,2.3]
                    tilt = .12*((k//2)%3-1)
                    loaded[20:25] = [up[0],tilt,up[2],19.85,.975]
                    swapped = loaded.copy()
                    swapped[1:3],swapped[28:] = loaded[28:],loaded[1:3]
                    delta = np.linalg.norm(new(v,loaded,up)-new(v,swapped,up),axis=1)*10.
                    order_delta = max(order_delta,delta[used].max())
                    # Reusing the same dispatch after a second tear must clear both CPD.
                    assert np.array_equal(single,new(v,cpd[:28],up))
                if k==0:
                    np.save(root/stage/'wpo.npy',pos.astype('<f4'))
            assert order_delta<.001, (stage, 'order affected support, mm',order_delta)
            assert outside<.001 and old_delta<.001 and (stage=='before' or peak>1.)
            report[stage] = dict(lips=lips,cords=cords,triangles=len(f),vertices=len(used),
                                 order_mm=float(order_delta),free_max_mm=float(peak),free_outside_mm=float(outside),baseline_mm=float(old_delta))
    print(json.dumps(report,indent=2))


if __name__=='__main__':
    run(*map(Path,sys.argv[1:]))
