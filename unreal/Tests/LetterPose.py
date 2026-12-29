"""Two Samara lettering failures from ReliefSpin, after real CordCut and TYRE_CONTACT.

From unreal/ with DXC and Vulkan as in ReliefSpin, then Python with bpy 4.3:
python3 Tests/LetterPose.py Saved/CheckArch/flex Saved/before Saved/after Saved/Letters
python3 Tests/ReliefView.py Saved/Letters 14 155 75
python3 Tests/ReliefView.py Saved/Letters 12 155 75 --section
"""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from scipy.spatial.transform import Rotation
from ArchSurface import length, normals, read_tyre
from LetterSeam import lettering
from TyreDispatch import compile_contact, dispatch


def capture(args):
    # The tick field in ReliefView stores relative degrees here. Fixed inspection
    # rotations in XYZ degrees, shared between the two meshes for each shot.
    views = [(-1, 155, 1, (-139.89, 32.16, 18.06)), (1, 75, 3, (-97.31, 49.32, -75.46))]
    args.out.mkdir(exist_ok=True, parents=True)
    scale = np.array([1., 16.5/17.85, 1.])
    phase = np.deg2rad(78.125)
    with ExitStack() as stack:
        temp = Path(stack.enter_context(TemporaryDirectory()))
        code = compile_contact(os.getenv('DXC', 'dxc'), Path('Content/Python/make_materials.py'))
        shader = dispatch(stack, code, 65536)
        for side, degree, expected, orientation in views:
            spin = phase + np.deg2rad(degree)
            up = np.array([-np.sin(spin), 0., np.cos(spin)])
            cpd = [8.63, 1., phase, side, 19.1, 0., 0., .45, *([0.]*12),
                   *up, 19.45, .975, 0., 1., 0., 0., 0., 0., 0.]
            basis = Rotation.from_euler('xyz', orientation, degrees=True).as_matrix()
            for state, cutter in [('before', args.before), ('after', args.after)]:
                args.cutter = cutter
                v, faces, tags, _ = read_tyre(args, dict(side=side, phase=phase, tear=1.), temp)
                points = shader(v, cpd, up)*scale
                n0 = normals(v[:, :3]*scale, faces)
                n1 = normals(points, faces)
                cos = (n0*n1).sum(1)/np.maximum(length(n0)*length(n1), 1.e-18)
                letters = lettering(v, faces, tags, side, mask=True)
                valid = letters & (length(n0) > 1.e-6)
                bad = valid & (cos < 0.)
                if bad.sum() != (expected if state == 'before' else 0):
                    raise ValueError(('unexpected lettering turns', degree, state, bad.sum()))
                world = points@basis
                if state == 'before':
                    target = world[faces[bad]].mean(axis=(0, 1))
                # ReliefView uses the 'rings' mask to isolate the coloured section.
                np.savez(args.out/f'{degree}-{state}.npz', points=world, faces=faces, tags=tags,
                         target=target, rings=letters, turn=bad, cpd=cpd, cosine=cos)
                print(degree, state, len(faces), letters.sum(), bad.sum(), cos[valid].min(),
                      50.*length(n1[bad]).sum())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('flex', 'before', 'after', 'out'):
        parser.add_argument(arg, type=Path)
    capture(parser.parse_args())
