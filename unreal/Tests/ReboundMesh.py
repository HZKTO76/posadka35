"""Evaluate CPD27 from the landing replay on the complete torn P35M tyre.

From unreal/ with NumPy, Vulkan and DXC:
python3 Tests/ReboundMesh.py CUT_DIR NEW/guard.csv NEW --before BASE/guard.csv --before-material BASE/material.py

All lengths in the output are world mm. Sag and flat span use the connected
centre line of the casing (centre groove for MT), not the lugs or severed lips.
Low is minimum signed clearance over all referenced vertices. Turns count
faces opposing the original normal in world units, not self-intersections.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, normals, plane, read, shape
from TyreDispatch import compile_contact, dispatch


FIELDS = (*KEY, 'state', 'weight', 'height_mm', 'drop_mm', 'visual_drop_mm',
          'before_sag_mm', 'after_sag_mm', 'before_flat_mm', 'after_flat_mm',
          'before_low_mm', 'after_low_mm', 'before_turns', 'after_turns',
          'before_turn_mm2', 'after_turn_mm2', 'shift_mm')


def centre_edges(v, f, model):
    radius = 28.48 if model == 3 else 26.95
    keep = (abs(v[:, 1]) < .0001) & (abs(np.hypot(v[:, 0], v[:, 2])-radius) < .0001)
    i, j = f.ravel(), np.roll(f, 1, 1).ravel()
    edge = np.column_stack((i, j))[keep[i] & keep[j]]
    # Every segment occurs twice in opposite directions, across UV splits.
    angle = np.arctan2(v[:, 2], v[:, 0])
    delta = angle[edge[:, 1]]-angle[edge[:, 0]]
    travel = np.arctan2(np.sin(delta), np.cos(delta))
    if (len(edge) != (384 if model == 3 else 96) or abs(travel.sum()) > .0001 or
            abs(abs(travel).sum()-4.*np.pi) > .0001):
        raise ValueError('Incomplete centre line or unexpected P35M profile')
    return edge


def chord(points, edge, row):
    # Project the ring into its rolling plane. Clip the actual mesh edges
    # to a 0.5 mm band at the lowest point, interpolating both endpoints.
    down = -np.array([row['ux'], row['uz']])
    down /= np.linalg.norm(down)
    p = points[edge][:, :, [0, 2]]*(10.*row['scale'])
    y = p@down
    x = p@(down[::-1]*[1., -1.])
    bottom = y.max()
    level = bottom-.5
    inside = y >= level
    # Select one direction; its opposite is already in the other triangle.
    a, b = y[inside[:, 0] & ~inside[:, 1]].T
    u, v = x[inside[:, 0] & ~inside[:, 1]].T
    if len(a) < 2:
        raise ValueError('No two ends of the bottom chord')
    return bottom, np.ptp(np.r_[x[inside], u+(level-a)*(v-u)/(b-a)])


def evaluate(v, f, model, rows, old_shader, shader):
    edge = centre_edges(v, f, model)
    ref = normals(v[:, :3], f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    used = np.unique(f)
    for key, r in rows:
        state = 'loaded' if r['support'] >= 0. else 'touchdown' if r['weight'] else 'clear'
        d = r['visual_drop']
        if not 0. <= d <= r['drop'] or (state != 'clear' and d != r['drop']):
            raise ValueError(('Invalid visual drop', key, r['drop'], d, state))
        if state == 'clear' and (r['rays'] or r['probes']):
            raise ValueError(('Unexpected point probe', key))
        a = shape(v, dict(r, rebound=0.), old_shader)
        b = shape(v, r, shader)
        if state == 'clear':
            # The previous plane's coefficients may still be stored in CPD.
            # Deliberately replace them while retaining the zero contact weight.
            changed = dict(r, c20=0., c21=-.25, c22=1., c23=16.)
            if not np.array_equal(b, shape(v, changed, shader)):
                raise ValueError(('Stale contact plane affects a free tyre', key))
        elif not np.array_equal(a, b):
            raise ValueError(('Loaded or touchdown mesh differs', key))
        scale = dims(r)
        floor = plane(r)
        bottom, _ = chord(v, edge, r)

        def sample(q):
            peak, span = chord(q, edge, r)
            low = 10.*((q[used]@floor).min()+r['height'])
            normal = normals(q*scale, f)
            flipped = valid & ((normal*ref/scale).sum(1) < 0.)
            area = 50.*np.linalg.norm(normal[flipped], axis=1).max(initial=0.)
            return bottom-peak, span, low, int(flipped.sum()), area

        old, new = sample(a), sample(b)
        if state == 'clear' and new[3]:
            raise ValueError(('Free casing flipped', key, new[3:]))
        shift = 10.*np.linalg.norm((b-a)*scale, axis=1).max()
        if (not np.isfinite((*old, *new, shift)).all() or new[2] < min(0., old[2])-.001 or
                (state == 'clear' and new[2] < -.001)):
            raise ValueError(('New penetration or non-finite result', key, old, new))
        yield dict(zip(FIELDS, (*key, state, r['weight'], 10.*r['height'], 10.*r['scale']*r['drop'],
                                10.*r['scale']*d, *[x for pair in zip(old, new) for x in pair], shift)))


def summaries(rows):
    for model in (3, 17):
        for hz in (120, 60, 30):
            for state in ('clear', 'touchdown', 'loaded'):
                group = [r for r in rows if r['id'] == model and r['state'] == state
                         and r['tick'] % (120//hz) == 0]
                if not group:
                    raise ValueError(('Missing frames', model, hz, state))
                result = dict(id=model, hz=hz, state=state, poses=len(group),
                              max_shift_mm=max(r['shift_mm'] for r in group))
                for k in ('before_', 'after_'):
                    for field in ('sag_mm', 'flat_mm'):
                        result[k+'median_'+field] = np.median([r[k+field] for r in group])
                    result[k+'low_mm'] = min(r[k+'low_mm'] for r in group)
                    result[k+'turns'] = sum(r[k+'turns'] for r in group)
                    result[k+'max_turn_mm2'] = max(r[k+'turn_mm2'] for r in group)
                if state == 'clear' and (result['after_median_flat_mm'] >= result['before_median_flat_mm']
                                         or result['after_median_sag_mm'] >= result['before_median_sag_mm']):
                    raise ValueError(('No airborne rebound', result))
                yield result


def run(cuts, guard, out, before, before_material, dxc, after_material=SOURCE):
    frames = read(guard)  # Also checks the matching 30/60 Hz presentation ticks.
    reference = read(before)
    if reference.keys() != frames.keys():
        raise ValueError('Different Step frames')
    for k, old in reference.items():
        if any(frames[k][field] != value for field, value in old.items()):
            raise ValueError(('Changed Step or contact data', k))
    rows = []
    with ExitStack() as stack:
        old_shader = dispatch(stack, compile_contact(dxc, before_material), 65536)
        shader = dispatch(stack, compile_contact(dxc, after_material), 65536)
        for model in (3, 17):
            for side in (-1, 1):
                selected = ((k, r) for k, r in frames.items() if k[:2] == (model, side))
                rows.extend(evaluate(*load(cuts, model, side), model, selected, old_shader, shader))
    counts = [sum(r['state'] == s for r in rows) for s in ('clear', 'touchdown', 'loaded')]
    if counts != [556, 32, 756]:
        raise ValueError(('Changed suspension or visual contact', counts))
    totals = list(summaries(rows))
    out.mkdir(exist_ok=True, parents=True)
    for name, data in [('ReboundMesh', rows), ('ReboundSummary', totals)]:
        with (out/(name+'.csv')).open('w') as fp:
            writer = csv.DictWriter(fp, fieldnames=list(data[0]), lineterminator='\n')
            writer.writeheader()
            writer.writerows(data)
    print(len(rows), 'unique Step poses, clear / touchdown / loaded', counts)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'out'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--before', type=Path, required=True)
    parser.add_argument('--before-material', type=Path, required=True)
    parser.add_argument('--after-material', type=Path, default=SOURCE)
    parser.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    run(**vars(parser.parse_args()))
