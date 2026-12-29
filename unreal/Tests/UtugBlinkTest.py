"""Check the actual Utug P35H blend, including lash roots and oblique closure."""
import argparse
import json
from pathlib import Path
import struct

import numpy as np

from UtugSource import ROOT, SRC, read_layer
from KasperEyesTest import front
from KasperGroomTest import hits
from KasperHead import decode
from KasperSeatScan import _crossings


def positions(layer, phase):
    vertices, _, keys = layer
    points = vertices['p'].copy()
    points[keys['id']] += keys['p']*phase
    return points


def visible(head, globe, centre, yaw=0., pitch=0., spacing=.25):
    y, p = np.deg2rad([yaw, pitch])
    cy, sy, cp, sp = np.cos(y), np.sin(y), np.cos(p), np.sin(p)
    rotation = np.array([[cy, sy*sp, sy*cp], [0., cp, -sp], [-sy, cy*sp, cy*cp]])

    def depth(mesh):
        points = (mesh['positions']-centre)@rotation+centre
        return front(dict(mesh, positions=points), centre, spacing)[2]

    return int(np.count_nonzero(depth(globe) > depth(head)))


def check(data):
    source = decode(SRC/'utug_cine.json')
    with (data/'runtime/utug.rig').open('rb') as stream:
        np.testing.assert_equal(struct.unpack('<4sII', stream.read(12)), (b'P35H', 2, 7))
        centres = np.fromfile(stream, '<f4', 6).reshape(2, 3)
        read_layer(stream)
        face, lashes, eyes = (read_layer(stream) for _ in range(3))
    np.testing.assert_array_equal(centres, source['eyes']['centers'])
    np.testing.assert_array_equal(face[1], source['triangles'])
    globe = dict(positions=eyes[0]['p'], triangles=eyes[1])
    guides = source['hair']['lash']
    parents = face[1][guides['triangle']]
    weights = guides['barycentric'].astype(float)
    counts = []
    root_error = 0.
    crossing = skin_hits = globe_hits = 0
    for step in range(33):
        points = positions(face, step/32.)
        head = dict(positions=points, triangles=face[1])
        counts.append([visible(head, globe, c) for c in centres])
        region = (points[:, 1] > 1.635) & (points[:, 1] < 1.68) & (points[:, 2] > .11)
        nearby = face[1][region[face[1]].any(1)]
        crossing += len(_crossings(points.astype(float)*1000., nearby))
        strands = positions(lashes, step/32.)
        roots = strands.reshape(-1, 3, 2, 3)[:, 0].astype(float).mean(1)
        expected = np.einsum('ij,ijk->ik', weights, points[parents])
        root_error = max(root_error, np.linalg.norm(roots-expected, axis=1).max()*1000.)
        brush = dict(positions=strands, triangles=lashes[1], strand_ids=np.arange(len(roots)))
        skin_hits += int(hits(dict(positions=points, triangles=nearby), brush).sum())
        globe_hits += int(hits(globe, brush).sum())

    leaks = sum(visible(head, globe, c, yaw, pitch, .125) for c in centres
                for yaw in (-35., -20., 0., 20., 35.) for pitch in (-15., 0., 15.))
    print(json.dumps(dict(steps=len(counts), crossings=crossing, root_error_mm=float(root_error),
                          lash_count=len(roots), skin_hits=skin_hits, globe_hits=globe_hits,
                          closure_views=30, leaks=leaks, visible_samples=counts), indent=2))
    if crossing or leaks or skin_hits or globe_hits or root_error > .0005:
        raise ValueError('Eye closure, crossings or lash attachment')
    if not np.all(np.diff(counts, axis=0) < 0):
        raise ValueError('Opening must decrease monotonically')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path, nargs='?', default=ROOT/'Content/PosadkaData')
    check(cli.parse_args().data)
