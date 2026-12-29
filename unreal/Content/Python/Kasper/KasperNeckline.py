"""Asymmetric neck opening of the red tee, after sewing the rolled edge.

Distances in the P35H bind frame in mm. +X points to the sling shoulder.
"""
import numpy as np
from KasperCloth import _smooth as ease
import KasperStance


def _shape(points):
    x, y, z = points.T
    # Displace both sides of the folded fabric and the supporting throat
    # in one frame. Leave the jaw, the back and the lower chest alone.
    side = np.tanh(x/83.)
    front = ease(26., 104., z)*ease(176., 85., abs(x))
    tension = (26.+27.*side+11.*ease(36., 95., x))*front
    # Round the change of slope where the loop turns up the shoulder.
    tension -= 1.7*front*np.exp(-((x-59.)/9.2)**2)
    down = tension*ease(1345., 1488., y)*ease(1545., 1501., y)
    # Expose the throat between the underside of the chin and the ribbing.
    lower = ease(1410., 1470., y)*ease(1544., 1496., y)
    cleft = (y-1519.-.12*x-.0009*x*x)/9.
    fold = np.exp(-cleft**2)*ease(1546., 1532., y)
    relief = front*(13.*lower-8.*fold)
    return np.column_stack((x, y-down, z+relief))


def throat(head):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    p = head['positions'][first].astype(float)*1000.
    active = (p[:, 1] < 1546.) & (p[:, 2] > 26.)
    fitted = p.copy()
    fitted[active] = _shape(p[active])
    # The submental fold sits above the opening and bends up at the
    # sides. Round the pad above the crease without pulling the neckline.
    x, y, z = p.T
    front = ease(64., 29., abs(x))*ease(122., 139., z)
    front *= ease(1510., 1516., y)*ease(1545., 1531., y)
    height = y-1516.5-.10*x-.0016*x*x
    valley = front*np.exp(-(height/5.5)**2)
    pad = front*np.exp(-((height-10.)/8.3)**2)
    fitted[:, 1] += .9*valley-1.8*pad
    fitted[:, 2] += 6.3*pad-5.9*valley
    out = (fitted*.001).astype('f4')
    from KasperHead import _normals
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    dirty = np.isin(ids, q[active[q].any(1)])
    n = head['normals'].copy()
    n[dirty] = _normals(fitted, q)[ids[dirty]]
    # Transfer the local crease occlusion to both copies of the UV split.
    ao = np.rint(head['ao']*(1.-.36*valley[ids])).astype('u1')
    return dict(head, positions=out[ids], normals=n, ao=ao)


def collar(body):
    p = body['positions'].astype(float)*1000.
    active = (p[:, 1] > 1345.) & (p[:, 1] < 1546.) & (p[:, 2] > 26.) & (abs(p[:, 0]) < 176.)
    p[active] = _shape(p[active])
    out = (p*.001).astype('f4')
    return dict(body, positions=out, normals=KasperStance._normals(body, out),
                cloth_positions=body['positions'])
