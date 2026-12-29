"""Inspect the torn right R13 with the actual material body on a Vulkan device.

Inputs: CordCut --heel at -pi/2, the prior make_materials.py and an output
folder. The comparison freezes the hub and the damage. The plane at 194.5 mm
corresponds to the nominal rolling radius minus the 86.3 mm collapse.
"""
import argparse
from contextlib import ExitStack
import csv
from itertools import groupby
import os
from pathlib import Path

import numpy as np

from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals
from TyreSurface import mesh

SCALE = np.array([1., 16.5/17.85, 1.])
SOURCE = Path('Content/Python/make_materials.py')


def axis(degrees):
    a = np.deg2rad(degrees)
    return np.array([-np.sin(a), 0., np.cos(a)])


def material(up, height=19.45, weight=.975, heel=1., rebound=0.):
    # Same slit, unseated bead and dent as TyreFootprint. CPD20..23
    # may be stale with CPD24 cleared. CPD25 selects the independent MT lugs.
    return [8.63, 1., -np.pi/2., 1., 19.1, 1., -1.5623758919, .52842043489,
            1.6249099504, -np.pi/2, .78104554717, *([0.]*9),
            *up, height, weight, 0., heel, rebound]


def inspect(v, f, shader, out, state, tags):
    ref = normals(v[:, :3]*SCALE, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    for pose, h, w in [('parked', 19.45, 0.), ('loaded', 19.45, .975)]:
        for i in range(720):
            deg = i*.5
            up = axis(deg)
            q = shader(v, material(up, h, w), up)
            normal = normals(q*SCALE, f)
            turn = valid & ((normal*ref).sum(1) < 0.)
            area = np.linalg.norm(normal[valid], axis=1)*50.
            # Independent design limit at the 7.5 mm rim stop, with a 3 mm
            # seated strip. Parked and historical profiles retain all 4 mm.
            lift_mm = .45*(7.5-3.) if state=='after' and w else 0.
            height = 10.*(q@up+19.85)-lift_mm
            patch = q[height < .5]@[up[2], 0., -up[0]]
            span = np.ptp(patch)*10. if len(patch) else 0.
            edge = 10.*np.linalg.norm(q[3595]-q[3594])
            if pose == 'loaded' and deg == 101.:
                frame = np.array([[up[2], 0., -up[0]], [0., SCALE[1], 0.], up])
                xyz = q@frame.T+[0., 0., h]
                np.savez_compressed(out/(state+'.npz'), xyz=xyz, faces=f, tags=tags,
                                    uv=v[:, 6:8], scale=SCALE, height=h)
            yield (state, pose, deg, int(turn.sum()), area.min(), height.min(), span, edge)


def critical(v, f, shaders):
    # A flat projection can collapse any edge parallel to the load.
    # Test both incident faces at the exact alignment of each channel
    # edge, even between the half-degree samples. The cross product
    # is evaluated in double precision on the float32 GPU positions.
    p, inv = np.unique(v[:, :3], axis=0, return_inverse=True)
    welded = inv.reshape(-1)[f]
    edges = np.vstack([welded[:, [i, (i+1)%3]] for i in range(3)])
    a, b = p[edges].transpose(1, 0, 2)
    d = a-b
    d *= np.sign((d*a).sum(1))[:, None]
    d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1.e-12)
    eligible = ((a[:, 1] == b[:, 1]) & (np.abs(a[:, 1]) <= 7.) &
                (np.hypot(a[:, 0], a[:, 2]) >= 27.5) & (np.hypot(b[:, 0], b[:, 2]) >= 27.5) &
                ((a*d).sum(1) > 19.85+3.5) & ((b*d).sum(1) > 19.85+3.5))
    def key(i):
        return tuple(sorted(edges[i]))
    for pair, indices in groupby(sorted(np.flatnonzero(eligible), key=key), key=key):
        i, j = indices
        up = -d[i]
        t = f[[i%len(f), j%len(f)]]
        small = v[t.ravel()]
        triangles = np.arange(6).reshape(2, 3)
        ref = normals(small[:, :3]*SCALE, triangles)
        endpoints = [np.flatnonzero(welded[i%len(f)] == k)[0] for k in pair]
        row = [*pair, np.rad2deg(np.arctan2(-up[0], up[2]))%360.]
        for shader in shaders:
            q = shader(small, material(up), up)*SCALE
            n = normals(q, triangles)
            row.extend([10.*np.linalg.norm(q[endpoints[0]]-q[endpoints[1]]),
                        50.*np.linalg.norm(n, axis=1).min(), int(((n*ref).sum(1)<0.).sum())])
        yield row


def save(path, names, rows):
    with path.open('w', newline='') as fp:
        writer = csv.writer(fp, lineterminator='\n')
        writer.writerow(names.split())
        writer.writerows(rows)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cut', 'before', 'out'):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    path = args.cut/'stock_samara_tyre_r.p35'
    v, f = mesh(path)
    # Both bevel densities keep the same critical tread edge.
    if ((len(v),len(f)) not in ((34690,29504),(34918,29732)) or
            not np.array_equal(f[12486], [3192,3594,3595])):
        raise ValueError('wrong heel topology or slit')
    tags = np.frombuffer(path.read_bytes(), np.uint8, offset=24, count=len(v)*36)[35::36]
    with ExitStack() as stack:
        compiler = os.environ.get('DXC', 'dxc')
        code = [compile_contact(compiler, path) for path in (args.before, SOURCE)]
        # Dispatch the full mesh with one work item per vertex.
        shaders = [dispatch(stack, body, len(v)) for body in code]
        rows = []
        for state, shader in zip(('before', 'after'), shaders):
            rows.extend(inspect(v, f, shader, args.out, state, tags))
        save(args.out/'Sweep.csv', 'state pose deg turns min_mm2 clearance_mm span_mm edge_mm', rows)
        for key, group in groupby(rows, key=lambda x: x[:2]):
            a = np.array([r[3:] for r in group])
            print(*key, len(a), 'turns', int(a[:,0].sum()), 'poses', np.count_nonzero(a[:,0]),
                  'min_area_mm2', a[:,1].min(), 'max_gap_mm', abs(a[:,2]).max(),
                  'min_span_mm', a[:,3].min(), 'mean_span_mm', a[:,3].mean(), flush=True)
            if abs(a[:,2]).max()>.001 or a[:,3].min()<300.:
                raise ValueError(('lost support', key))
            if key[0]=='after' and (a[:,0].any() or a[:,1].min()<=0.):
                raise ValueError(('folded or collapsed triangle', key))
        tiny = [dispatch(stack, body, 6) for body in code]
        edges = list(critical(v, f, tiny))
        save(args.out/'Edges.csv', 'a b deg old_mm old_mm2 old_turns new_mm new_mm2 new_turns', edges)
        e = np.array(edges)
        for i in (3,6):
            print(len(e), 'edges below 1 micron', (e[:,i]<.001).sum(),
                  'min_mm', e[:,i].min(), 'min_mm2', e[:,i+1].min(), 'turns', int(e[:,i+2].sum()))
        if len(e)!=944 or e[:,8].any() or e[:,6].min()<.001 or e[:,7].min()<=0.:
            raise ValueError('lost a channel edge at its critical angle')


if __name__ == '__main__':
    main()
