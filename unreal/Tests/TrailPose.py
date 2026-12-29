"""Niva MT at step 7 of the dry landing, using SidewallCross and the current HLSL.

From unreal/ with DXC and Vulkan, then with bpy 4.3:
python3 Tests/TrailPose.py guard.csv before_cuts after_cuts Saved/TrailView
python3 Tests/ReliefView.py Saved/TrailView 14 7
python3 Tests/ReliefView.py Saved/TrailView 12 7 --section
"""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from scipy.spatial.transform import Rotation
from LandingTrace import SOURCE, dims, load, read, shape
from SidewallCross import build
from StampCross import Tyre
from TyreDispatch import compile_contact, dispatch


def band(v, faces):
    # Undo the 48-chord projection from P35Sidewall::Point. Each buried
    # edge is 0.055 cm from the crest and carries U=-12.79.
    x, z, u = v[:, 0], v[:, 2], v[:, 6]
    angle = np.arctan2(z, x)
    step = np.pi/24.
    r = np.hypot(x, z)*np.cos(angle % step-step/2)/np.cos(step/2)
    slope = (u+12.60)/-.19
    return np.logical_or.reduce([
        (np.abs(r-22.96-sign*.055*slope) < 1.e-5)[faces].all(axis=1)
        for sign in (-1, 1)])


def capture(args):
    args.out.mkdir(exist_ok=True, parents=True)
    row = read(args.guard)[17, 1, 0, -.027, .031, 7]
    # A rigid inspection rotation for both versions. The second view
    # looks along the inner slope, perpendicular to the old long chord.
    basis = Rotation.from_euler('xyz', (17.684, -30.28, -24.043), degrees=True).as_matrix()
    with ExitStack() as stack:
        scan = build(Path(stack.enter_context(TemporaryDirectory())))
        shader = dispatch(stack, compile_contact(os.getenv('DXC', 'dxc'), SOURCE), 65536)
        for state, folder in [('before', args.before), ('after', args.after)]:
            tyre = Tyre(folder, 17, 1)
            v, faces = load(folder, 17, 1)
            if not np.array_equal(tyre.points[tyre.faces], v[faces, :3]):
                raise ValueError('unexpected P35M topology')
            tyre.faces = faces
            tags = np.frombuffer((folder/'stock_niva_trail_tyre_r.p35').read_bytes(),
                                 np.uint8, len(v)*36, offset=24)[35::36]
            rest, initial = tyre.contact(scan, v[:, :3]*dims(row))
            p = shape(v, row, shader)*dims(row)
            status, final = tyre.contact(scan, p)
            # Same entry test as SidewallCross. Reclassify each new face
            # from its own geometry, including the undeformed clearance.
            ring = tyre.prints & band(v, faces)
            entering = ((status & 2) != 0) & ((rest & 2) == 0) & (initial[:, 0] > 1.e-6)
            entering &= np.isfinite(initial[:, 0]) & ring[tyre.prints]
            highlight = np.zeros(len(faces), dtype=bool)
            highlight[tyre.prints] = entering
            world = p@basis
            if state == 'before':
                i = np.argmin(np.where(entering, final[:, 0], np.inf))
                face = np.flatnonzero(tyre.prints)[i]
                if not entering[i] or face != 11388:
                    raise ValueError(('wrong reference mesh or frame', face))
                target = world[faces[face]].mean(axis=0)
            if not ring.any():
                raise ValueError('ring not found')
            # ReliefView uses the turn mask for red. Here it denotes a
            # newly penetrating triangle, not a normal reversal.
            np.savez_compressed(args.out/f'7-{state}.npz', points=world, faces=faces, tags=tags,
                                target=target, rings=ring, turn=highlight)
            print(state, 'ring faces', ring.sum(), 'entering', entering.sum(),
                  'depth mm', max(0., -final[entering, 0].min(initial=0.)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('guard', 'before', 'after', 'out'):
        parser.add_argument(arg, type=Path)
    capture(parser.parse_args())
