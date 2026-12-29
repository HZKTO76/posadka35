"""Matched P35M exports at the first dry landing on the right MT tyre.
Pass the resulting directory to ReliefView.py with tick 7.
"""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path

import numpy as np
from scipy.spatial.transform import Rotation

from LandingTrace import SOURCE, dims, load, read, shape
from StampCross import Tyre
from TrailMarks import crests, crossings, marks
from TyreDispatch import compile_contact, dispatch


def capture(args):
    args.out.mkdir(exist_ok=True, parents=True)
    row = read(args.guard)[17, 1, 0, 0., 0., 7]
    # Keep the camera in the same position relative to the first crest.
    # Use the unmodified P35M indices and the shader displacements.
    basis = Rotation.from_euler('xyz', (14., -23., -15.), degrees=True).as_matrix()
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(os.getenv('DXC', 'dxc'), SOURCE), 65536)
        for state, folder in [('before', args.before), ('after', args.after)]:
            tyre = Tyre(folder, 17, 1)
            v, faces = load(folder, 17, 1)
            edges = crests(v, faces, tyre)
            p = shape(v, row, shader)*dims(row)
            world = p@basis
            hit = crossings(p, edges, faces[tyre.base])
            group = marks(v, faces, tyre)
            highlight = np.zeros(len(faces), dtype=bool)
            for edge in edges[hit]:
                # Each bevel has its own vertices on the shared crest.
                on_edge = np.zeros(len(v), dtype=bool)
                for vertex in edge:
                    on_edge |= (v[:, :3] == v[vertex, :3]).all(1)
                highlight |= group & (on_edge[faces].sum(1) == 2)
            if state == 'before':
                if hit.sum() != 1 or highlight.sum() != 2:
                    raise ValueError('expected the long MT crest from 17cd1ca')
                target = world[edges[hit]].mean(axis=(0, 1))
            elif hit.any():
                raise ValueError('MT crest still crosses casing')
            tags = np.frombuffer((folder/'stock_niva_trail_tyre_r.p35').read_bytes(),
                                 np.uint8, len(v)*36, offset=24)[35::36]
            np.savez_compressed(args.out/f'7-{state}.npz', points=world, faces=faces, tags=tags,
                                target=target, rings=group, turn=highlight)
            print(state, 'mark faces', group.sum(), 'crest hits', hit.sum(), 'center', target)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('guard', 'before', 'after', 'out'):
        parser.add_argument(arg, type=Path)
    capture(parser.parse_args())
