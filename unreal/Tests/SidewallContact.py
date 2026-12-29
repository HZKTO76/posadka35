"""Compare pressed sidewalls at every Step pose, with identical P35M and CPD.

Use the 120 Hz solver stream. LandingTrace.read verifies the 30 and 60 Hz
presentations against it. The shader runs through DXC and Vulkan outside UE.
Lengths and triangle areas in the report are world mm and mm².
old/new retain the original isolated shoulder comparison. By default the
current_* fields also verify the actual material against the full CPU shape.
Pass --after for a strict comparison of an explicit historical pair only.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import tempfile

import numpy as np

import TyreMotion
from LandingTrace import KEY, dims, load, plane, read, shape
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals
from TornContact import tread_mask


def measure(vertices, faces, rows, shaders, model, current=None):
    used = np.unique(faces)
    p = vertices[:, :3]
    ref = normals(p, faces)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    protected = np.abs(p[:, 1]) <= (8.24 if model == 17 else 7.)
    if model == 17:
        protected |= tread_mask(vertices, faces, np.arange(len(vertices)))
    if current is not None:
        profile = TyreMotion.profile(vertices,faces,model)
    for key, row in rows:
        scale = dims(row)
        state = 'loaded' if row['support'] >= 0. else 'touchdown' if row['weight'] else 'clear'
        pair = [shape(vertices, row, shader) for shader in shaders]
        diff = 10.*np.linalg.norm((pair[1]-pair[0])*scale, axis=1)
        out = dict(zip(KEY, key))
        out.update(state=state, shift_mm=diff[used].max(), protected_mm=diff[protected].max())
        before = None
        for phase, q in zip(('old', 'new'), pair):
            n = normals(q*scale, faces)
            world = ref/scale
            signed = (n*world).sum(axis=1)
            length = np.linalg.norm(n, axis=1)
            cosine = signed / np.maximum(1.e-18, length*np.linalg.norm(world, axis=1))
            turns = valid & (signed < 0.)
            if before is None:
                before = turns
            out[phase+'_turns'] = int(turns.sum())
            out[phase+'_max_area_mm2'] = 50.*length[turns].max(initial=0.)
            out[phase+'_min_cos'] = cosine[valid].min()
            out[phase+'_low_mm'] = 10.*((q[used]@plane(row)).min()+row['height'])
            out[phase+'_wpo_mm'] = 10.*np.linalg.norm((q[used]-p[used])*scale, axis=1).max()
        out['added'] = int((turns & ~before).sum())
        if current is not None:
            out.update(TyreMotion.compare(vertices,faces,row,profile,pair[1],current))
        yield out


def replay(cuts, guard, before, after, dxc, out, shoulder=None):
    frames = read(guard)
    # The old shader is identical, but its reference count depends on
    # whether we are checking the original cuts or paired bevel strips.
    samara = tuple(len(load(cuts, 3, side)[1]) for side in (-1, 1))
    previous = {(30429, 30176): 6, (29311, 29071): 3, (28798, 28691): 3,
                (28775, 28716): 5, (28895, 28776): 5}
    # The 20 micron casing snap at full MT cuts removes eight folds
    # under the old control shader. The current shader must still have zero.
    trail = tuple(len(load(cuts, 17, side)[1]) for side in (-1, 1))
    # Paired radial strips change the facet count again. Require the exact
    # count on the legacy shader and keep the zero-turn rule for the new one.
    old_trail = {(36940, 36718): 40, (36192, 36235): 22}.get(trail, 48)
    if samara not in previous:
        raise ValueError(('unknown Samara reference meshes', samara))
    with ExitStack() as stack:
        current = None
        if after is None:
            TyreMotion.validate_trace(frames)
            after = shoulder or TyreMotion.shoulder_material(stack.enter_context(tempfile.TemporaryDirectory()))
            current = TyreMotion.live_shaders(stack,dxc)
        shaders = [dispatch(stack, compile_contact(dxc, src), 65536) for src in (before, after)]
        results = []
        for model in (3, 17):
            for side in (-1, 1):
                rows = ((k, r) for k, r in frames.items() if k[:2] == (model, side))
                results.extend(measure(*load(cuts, model, side), rows, shaders, model, current))
    with out.open('w') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(results[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(results)
    for model in (3, 17):
        if sum(r['old_turns'] for r in results if r['id'] == model) != {3:previous[samara],17:old_trail}[model]:
            raise ValueError(('unexpected baseline wheel, material or poses',model))
        for state in ('clear', 'touchdown', 'loaded'):
            group = [r for r in results if r['id'] == model and r['state'] == state]
            print(model, state, len(group), 'turns', sum(r['old_turns'] for r in group),
                  '->', sum(r['new_turns'] for r in group),
                  'lowest mm', min(r['new_low_mm'] for r in group),
                  'shift mm', max(r['shift_mm'] for r in group))
    if current is not None:
        TyreMotion.require_motion(results)
    for r in results:
        if (not all(np.isfinite(v) for k, v in r.items() if k != 'state') or
                r['added'] or r['new_turns'] or r['new_min_cos'] <= 0. or r['new_wpo_mm'] > 120. or
                r['new_low_mm'] < r['old_low_mm']-.001 or r['protected_mm'] or
                (r['state'] == 'clear' and r['shift_mm']) or r['shift_mm'] > 1.1):
            raise ValueError(('sidewall regression', r))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts', 'guard', 'before', 'out'):
        cli.add_argument(name, type=Path)
    source = cli.add_mutually_exclusive_group()
    source.add_argument('--after', type=Path, help='strict historical pair only')
    source.add_argument('--shoulder', type=Path, help='local copy of 653d6bc material for a shallow checkout')
    cli.add_argument('--dxc', default=os.environ.get('DXC', 'dxc'))
    replay(**vars(cli.parse_args()))
