"""Samara R13 ring and mould mark seams after CordCut and TYRE_CONTACT, from unreal/.
python3 Tests/ReliefSeam.py Saved/CheckArch/flex Saved/CheckArch/CordCut > seam.csv
Uses the Vulkan/DXC environment of ArchSurface. --sweep covers a 7.5 degree sector.
Use --tip to check the narrow threshold of the sector broad phase.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import sys
import tempfile

import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from ArchSurface import length, read_tyre
from TyreDispatch import compile_contact, dispatch


def bevels(v, faces, tags, side):
    # P35Sidewall::Bead uses 48 straight chords and two slopes meeting at
    # U=-12.60. Undo the chord shortening to identify all three long rings,
    # including interpolated points on the diagonals. Curl changes Y only.
    p = v[:, :3]
    step = np.pi/24.
    angle = np.arctan2(p[:, 2], p[:, 0])
    r = np.hypot(p[:, 0], p[:, 2])*np.cos(angle % step-.5*step)/np.cos(.5*step)
    u = (v[:, 6]+12.60)/-.19
    outside = (tags == 255) & (side*p[:, 1] > 7.) & (u > -.0001) & (u < 1.0001)
    keep = np.zeros(len(faces), bool)
    for radius, half in ((22.96, .055), (23.916, .080), (25.998, .065)):
        for sign in (-1, 1):
            mask = outside & (np.abs(r - radius - sign*half*u) < 1.e-5)
            keep |= mask[faces].all(axis=1)
    # Long radial marks, including both triangular ends. Lettering and the
    # inner arrows lie below this annulus. Use the largest connected component to exclude the carcass.
    ticks = outside & (r > 24.04) & (r < 25.87)
    points, ids = np.unique(p, axis=0, return_inverse=True)
    a, b, c = ids.reshape(-1)[faces].T
    edges = np.r_[a, b, c], np.r_[b, c, a]
    graph = csr_matrix((np.ones(len(edges[0])), edges), shape=(len(points),)*2)
    _, components = connected_components(graph, directed=False)
    labels = components[a]
    shell = labels == np.argmax(np.bincount(labels))
    marks = ticks[faces].all(axis=1) & ~shell
    if marks.sum() < 12*13*5:
        raise ValueError(('missing marks', marks.sum()))
    return keep, marks, u


def joints(v, faces, tags, side, phase, tear):
    keep, marks, u = bevels(v, faces, tags, side)
    keep |= marks
    p = v[:, :3]
    edges = faces[keep][:, [[0,1], [1,2], [2,0]]].reshape(-1, 2)
    edges = edges[u[edges].min(axis=1) < .9999]  # undersides intentionally open
    xyz = p[edges].reshape(-1, 3)
    # Treat sin(2*pi) as zero at the wrap. Keep the original render IDs,
    # since each wedge can have its own UVs, normal and shader displacement.
    _, ids = np.unique(np.where(np.abs(xyz)<1.e-10, 0., xyz), axis=0, return_inverse=True)
    ids = ids.reshape(-1, 2)
    order = ids.argsort(axis=1)
    edges = np.take_along_axis(edges, order, axis=1)
    ids = np.take_along_axis(ids, order, axis=1)
    _, first, index, count = np.unique(ids, axis=0, return_index=True, return_inverse=True, return_counts=True)
    if (count > 2).any() or (count == 2).sum() < 680:
        raise ValueError('unexpected ring topology')
    boundary = edges[first[count == 1]]
    a = p[boundary]
    x = a[...,0]*np.cos(phase)+a[...,2]*np.sin(phase) - (19.1+.53*(28.48-19.1))
    z = a[...,2]*np.cos(phase)-a[...,0]*np.sin(phase)+.52*x
    # Both endpoints of a deliberate slit edge must be inside the slit
    # envelope (peak corrugation 0.20 cm). A crest cannot be left one-sided.
    slit = ((np.abs(z) <= .66*tear+.21) & (np.abs(x) <= 2.)).all(axis=1)
    crest = (u[boundary] < .0001).all(axis=1)
    broken = boundary[~slit | crest]
    pairs = first[index.reshape(-1)]
    other = np.flatnonzero(pairs != np.arange(len(edges)))
    return edges[pairs[other]], edges[other], broken


def seam_error(q, a, b, broken, original):
    gap = length(q[a.ravel()]-q[b.ravel()]).max()
    # When one whole chord faces several subsegments, measure the distance
    # to that chord after displacement using the original T-junction IDs.
    indices = np.unique(broken)
    for i, j in broken:
        d = original[j]-original[i]
        if d@d < .178**2:
            continue
        x = original[indices]-original[i]
        t = x@d/(d@d)
        interior = (t > 1.e-5) & (t < .99999) & (length(x-t[:,None]*d) < 1.e-5)
        if interior.any():
            y = q[indices[interior]]-q[i]
            e = q[j]-q[i]
            projection = np.clip(y@e/(e@e), 0., 1.)
            gap = max(gap, length(y-projection[:,None]*e).max())
    return 10.*gap


def scan(args, folder, shader):
    angles = np.arange(150)*.05 if args.sweep else args.angles
    # Fully deflated tyre at the patch transition. At 167.5 degrees a
    # single unsplit outer crest let the other 31 samples pull apart.
    scale = np.array([1., 16.5/17.85, 1.])
    for side in (-1, 1):
        for degree in angles:
            phase = np.deg2rad(degree)
            for tear in (.658, 1.):
                v, f, tags, _ = read_tyre(args, dict(phase=phase, side=side, tear=tear), folder)
                a, b, broken = joints(v, f, tags, side, phase, tear)
                gap = 0.
                for spin in np.deg2rad([37.5, 150., 160., 167.5]):
                    up = np.array([-np.sin(spin), 0., np.cos(spin)])
                    cpd = [8.63,tear,phase,side,19.1,0.,0.,.45,*([0.]*12), *up,19.45,.975,0.,1.,0.,0.,0.]
                    q = shader(v, cpd+[0.,0.], up)*scale
                    gap = max(gap, seam_error(q, a, b, broken, v[:, :3]))
                yield side, degree, tear, len(a), len(broken), gap


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('flex', type=Path)
    cli.add_argument('cutter', type=Path)
    sample = cli.add_mutually_exclusive_group()
    sample.add_argument('--sweep', action='store_true')
    # At 5.083 degrees the end of the outer bevel reaches |Z| > 5 cm
    # in slit coordinates before the crest leaves its refinement band.
    sample.add_argument('--tip', action='store_const', dest='angles', const=(5.083,),
                        default=(0., 1.7, 2.75, 2.8, 3.35, 4.15, 4.75, 6.9, 7.4))
    args = cli.parse_args()
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('side phase_deg tear pairs unmatched max_gap_mm'.split())
    failures = []
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        code = compile_contact(os.getenv('DXC','dxc'), Path('Content/Python/make_materials.py'))
        shader = dispatch(stack, code, 65536)
        for row in scan(args, folder, shader):
            out.writerow(row)
            if row[-2] or row[-1] > .001:
                failures.append(row)
    if failures:
        raise ValueError(('ring seams', len(failures), failures[0]))


if __name__ == '__main__':
    main()
