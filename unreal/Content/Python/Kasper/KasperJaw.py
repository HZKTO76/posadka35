"""Final silhouette fit in P35H millimetres, before fitting the neckline and grooming."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals


def fit(head, melange=False):
    # Work on the unsplit cage. Both UV patches and the roots of the
    # goatee must see the same shape on either side of the jaw seam.
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    source = head['positions'][first]
    points = source.astype(float)*1000.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    x, y, z = points.T
    width = abs(x)
    outer = np.ones(len(first), bool)
    outer[ids[head['source_uv'][:, 1] > .86]] = False

    # Unroll the very short turn below the point of the chin. Vertices
    # under the goatee are much closer together than those of the neck.
    # Relax the two axes of the sagittal section, retaining asymmetry.
    depth = y-1551.-.30*width
    chin = outer*ease(46., 11., width)*ease(123., 144., z)
    chin *= ease(22., 7., abs(depth))*ease(1582., 1567., y)
    i = q.ravel()
    j = np.roll(q, 1, axis=1).ravel()
    act = chin[i] > 0.
    i, j = i[act], j[act]
    weight = .78*chin/np.maximum(1, np.bincount(i, minlength=len(first)))
    for _ in range(19):
        for v in (y, z):
            v += weight*np.bincount(i, weights=v[j]-v[i], minlength=len(first))
    z += chin*1.25*ease(1572., 1550., y)
    # Move the widest part of the lower cheek towards the collar and
    # retain more volume at the front than in the recess below the ear.
    lower = ease(1517., 1572., y)
    lateral = ease(56., 115., width)*ease(-54., 24., z)
    lateral *= outer*lower*ease(1629., 1580., y)
    scale = (10. if melange else 6.) + 2.2*ease(1562., 1600., y)
    carry = lateral*scale*(1.+.028*np.tanh(x/64.))
    if not melange:
        # Preserve the broader lower cheek on the standing portrait.
        pad = outer*ease(56., 106., width)*ease(-50., 32., z)
        pad *= ease(1518., 1560., y)*ease(1629., 1593., y)*ease(127., 59., z)
        # Ease into the collar so the links can follow the neck.
        pad *= .54+.46*ease(1535., 1598., y)
        carry -= pad*(10.-1.1*np.tanh(x/64.))
    x -= np.sign(x)*carry
    z -= .23*carry*np.tanh((z-42.)/50.)
    # Redistribute the broad radial bend under the ear across the neck
    # rings. Preserve heights and azimuths, especially near the ear lobe.
    side = ease(56., 89., width)*ease(-18., 28., z)*ease(127., 101., z)
    blend = outer*side*ease(1565., 1585., y)*ease(1626., 1616., y)
    i, j = q.ravel(), np.roll(q, 1, axis=1).ravel()
    act = blend[i] > 0.
    i, j = i[act], j[act]
    d = np.linalg.norm(points[i]-points[j], axis=1)
    gain = .44*blend/np.maximum(1.e-8, np.bincount(i, weights=1./d, minlength=len(first)))
    radius = np.hypot(x, z-42.)
    relaxed = radius.copy()
    for _ in range(5):
        step = np.bincount(i, weights=(relaxed[j]-relaxed[i])/d, minlength=len(first))
        relaxed += gain*step
    shift = (relaxed-radius)/np.maximum(radius, 1.)
    x += x*shift
    z += (z-42.)*shift
    p = (points*.001).astype('f4')
    moved = (p != source).any(1)
    dirty = np.zeros(len(first), bool)
    dirty[q[moved[q].any(1)]] = True
    n = head['normals'].copy()
    n[dirty[ids]] = _normals(points, q)[ids[dirty[ids]]]
    ao = head['ao'].astype(float)
    ao += .41*chin[ids]*np.maximum(239.-ao, 0.)
    return dict(head, positions=p[ids], normals=n, ao=np.rint(ao).astype('u1'))
