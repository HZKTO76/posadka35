"""Replay one physical 2114 landing with two TYRE_CONTACT versions on the same torn mesh.

From unreal/ with DXC, Vulkan, NumPy and SciPy. Inputs are the wheel trace from
LandingActor.py --wheel and the left factory Samara mesh after TyreFlex.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess

import numpy as np

from LandingActor import check_wheel
from LandingTrace import SOURCE, load
from ReliefSeam import joints, seam_error
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


def measure(args):
    check_wheel(args.pose)
    with args.pose.open() as stream:
        rows = [{k:float(x) for k,x in row.items()} for row in csv.DictReader(stream)][3:]
    r = rows[0]
    cut = args.out/'cut'
    subprocess.run([args.cutter, args.flex, cut, str(r['site']), str(r['tear']),
                    'stock_samara_tyre_l', '--heel'], check=True)
    v, f = load(cut, 3, -1)
    ids = np.unique(f)
    raw = (cut/'stock_samara_tyre_l.p35').read_bytes()
    tags = np.frombuffer(raw, np.uint8, len(v)*36, offset=24)[35::36]
    pairs = joints(v, f, tags, -1, r['site'], r['tear'])
    p = v[:, :3]
    radius = np.hypot(p[:, 0], p[:, 2])
    tread = (radius > 26.01) & (np.abs(p[:, 1]) < 8.45)
    bead = radius < r['flange'] + .26
    if set(tags[ids]) != {250,251,255} or not bead.any():
        raise ValueError('missing cord, bevel, rubber or bead')
    with ExitStack() as stack:
        shaders = [dispatch(stack, compile_contact(args.dxc, src), 65536) for src in (args.before, SOURCE)]
        for pose in rows:
            if any(pose[k] != r[k] for k in ('site','tear','flange')):
                raise ValueError('cut changed during landing')
            tick = int(pose['tick'])
            def fields(*names):
                return np.array([pose[k] for k in names])
            scale = fields('scale','width','scale')
            up, ahead = fields('ux','uy','uz'), fields('fx','fy','fz')
            n = (up-.18*ahead)/np.hypot(1.,.18)
            x = (ahead+.18*up)/np.hypot(1.,.18)
            basis = np.column_stack((x, np.cross(n,x), n))
            plane = fields('c20','c21','c22','c23')
            if not np.allclose(plane, [*(scale*n),pose['height']], rtol=0., atol=1.e-5):
                raise ValueError(('road normal',tick))
            cpd = [*fields('drop','tear','site'), -1., *fields('flange','shift','angle','arc'),
                   *([0.]*12), *plane, pose['weight'], 0., 1., pose['rebound']]
            record = dict(tick=tick, pressure=pose['air'], pairs=len(pairs[0]))
            ref = normals(p*scale, f)
            valid = np.linalg.norm(ref,axis=1) > 1.e-6
            for name,run in zip(('before','after'), shaders):
                q = run(v, cpd, up)
                world = q*scale@basis + [0.,0.,pose['height']]
                height = world[:,2]*10.
                area = normals(q*scale, f)
                turns = valid & ((ref*area).sum(1) < 0.)
                record[name+'_mm'] = height[ids].min()
                record[name+'_turns'] = int(turns.sum())
                if name == 'before':
                    original = q
                else:
                    delta = 10.*np.linalg.norm((q-original)*scale,axis=1)
                    record.update(tread_mm=height[ids[tread[ids]]].min(),
                                  other_mm=height[ids[~tread[ids]]].min(),
                                  lip_mm=height[ids[tags[ids]==251]].min(),
                                  cord_mm=height[ids[tags[ids]==250]].min(),
                                  shift_mm=delta[ids].max(), bead_mm=delta[bead].max(),
                                  seam_mm=seam_error(q*scale, *pairs, p),
                                  collapsed=int((valid & (np.linalg.norm(area,axis=1) < 1.e-10)).sum()))
                    if (not np.isfinite(list(record.values())).all() or turns.any() or record['collapsed'] or
                            record['bead_mm'] > .001 or record['seam_mm'] > .001 or
                            not -.02 <= record['after_mm'] <= .02 or record['shift_mm'] > 5.01):
                        raise ValueError(record)
                if tick == args.tick:
                    np.savez_compressed(args.out/(name+'.npz'), xyz=world, faces=f, tags=tags,
                                        basis=basis, scale=scale, height=pose['height'])
            yield record


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('pose','flex','cutter','before','out'):
        cli.add_argument(key,type=Path)
    cli.add_argument('--tick',type=int,default=19,choices=range(4,33))
    cli.add_argument('--dxc',default=os.environ.get('DXC','dxc'))
    opts = cli.parse_args()
    opts.out.mkdir(parents=True,exist_ok=True)
    samples = list(measure(opts))
    if min(r['before_mm'] for r in samples) > -4.67 or sum(r['before_turns'] for r in samples) != 1:
        raise ValueError('expected the 35f279a reference material and geometry')
    with (opts.out/'contact.csv').open('w') as stream:
        log = csv.DictWriter(stream, fieldnames=list(samples[0]), lineterminator='\n')
        log.writeheader()
        log.writerows(samples)
    print(len(samples), 'poses, minimum mm', *(min(r[s+'_mm'] for r in samples) for s in ('before','after')))
