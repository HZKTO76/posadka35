"""Wet eyelid margins in Kasper's open face chart. Units are millimetres."""
import numpy as np

import KasperSeal
from KasperCloth import _smooth as ease


def _margins(head):
    # Ring 7 is the actual line of contact on closure. Use the same
    # vertices in the open chart, welding duplicate UV seam points.
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    quads = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    rings = np.stack([grid[7] for grid in KasperSeal.strips(quads)])
    return head['positions'][first[rings]]*1000.


def apply(xyz, rgb, n, packed, head):
    loops = _margins(head)
    x, y, z = np.moveaxis(xyz, -1, 0)
    low = loops.min((0, 1))-1.2
    high = loops.max((0, 1))+1.2
    r, c = np.nonzero((x > low[0]) & (x < high[0]) & (y > low[1]) &
                      (y < high[1]) & (z > low[2]) & (z < high[2]))
    if not len(r):
        return
    points = xyz[r, c]
    d2 = np.full(len(points), np.inf)
    # Measure distance in 3D so the effect follows the turn into the socket,
    # without colouring the skin directly in front of or behind that edge.
    for loop in loops:
        for a, v in zip(loop, np.roll(loop, -1, axis=0)-loop):
            offset = points-a
            t = np.clip((offset@v)/(v@v), 0., 1.)
            np.minimum(d2, np.sum((offset-t[:, None]*v)**2, axis=1), out=d2)
    side, height = abs(points[:, 0]), points[:, 1]
    inner = ease(21., 14., side)
    lower = ease(1660., 1657., height)
    distance = np.sqrt(d2)
    film = ease(.79+.20*lower+.09*inner, .14, distance)
    flush = ease(1.18, .17, distance)*(.82+.18*inner)
    rgb[r, c] += flush[:, None]*[-3., -14., -8.]
    # Smooth the pore relief. The caller normalises the whole chart.
    n[r, c, :2] *= (1.-.89*film[:, None])
    # Face adds .07 to R/255 for roughness and scales G/255 by .41 for
    # specular. Approximate the tear film at the rim without painting light.
    packed[r, c, :2] += film[:, None]*([35., 163.]-packed[r, c, :2])
