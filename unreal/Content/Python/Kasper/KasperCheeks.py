"""Round the transition between Kasper's jowl and neck, in mm."""
import numpy as np

from KasperHead import _normals
from KasperStance import _smooth


def fit(head):
    """Apply after expression fitting to both endpoints of the same portrait."""
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    points = head['positions'][first].astype('f8')*1000.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    x, y, z = points.T
    width = abs(x)

    # Measure forward from each lateral contour around the chain's neck
    # axis. Stay above its support faces, following the drop to the front.
    angle = np.rad2deg(np.arctan2(z-42., width))
    radius = np.hypot(x, z-42.)
    low = np.interp(angle, (0., 10., 20., 30., 40., 50.), (1575., 1569., 1564., 1549., 1538., 1530.))
    high = 1615.+12.*_smooth(72., 97., z)
    mask = (_smooth(low, low+29., y)*_smooth(high, high-35., y)
            *_smooth(62., 83., width)*_smooth(21., 55., z))
    # Pin the lobe plus one quad ring to retain its shading across UV cuts.
    ear = (y >= 1616.) & (y < 1652.) & (z > 34.) & (z < 77.) & (width > 66.)
    mask[q[ear[q].any(1)]] = 0.

    # Take most volume out of the forward corner. Relax the remaining
    # radius along actual cage edges to merge it into the sides, keeping
    # the height and angular position of every vertex.
    # Leave the front silhouette nearly unchanged, fading the adjustment
    # in towards the excess volume in the three-quarter view.
    mask *= _smooth(6., 31., angle)
    delta = 12.5*np.exp(-((angle-35.)/16.)**2-((y-1590.)/31.)**2)*mask
    i, j = q.ravel(), np.roll(q, 1, axis=1).ravel()
    active = mask[i] > 0.
    i, j = i[active], j[active]
    w = 1./np.linalg.norm(points[i]-points[j], axis=1)
    gain = .62*mask/np.maximum(1.e-6, np.bincount(i, weights=w, minlength=len(points)))
    for _ in range(14):
        r = radius-delta
        delta += gain*np.bincount(i, weights=(r[i]-r[j])*w, minlength=len(points))
    fraction = delta/np.maximum(radius, 1.)
    points[:, 0] -= fraction*x
    points[:, 2] -= fraction*(z-42.)

    position = (points*.001).astype('f4')
    moved = (position != head['positions'][first]).any(1)
    dirty = np.zeros(len(points), dtype=bool)
    dirty[q[moved[q].any(1)]] = True
    normal = head['normals'].copy()
    normal[dirty[ids]] = _normals(points, q)[ids[dirty[ids]]]
    return dict(head, positions=position[ids], normals=normal)
