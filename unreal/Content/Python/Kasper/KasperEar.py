"""Separate Kasper's pinched lobules from the adjacent cheek, in mm."""
import numpy as np
from KasperHead import _normals
from KasperStance import _smooth


def fit(head):
    """Apply to both fitted P35H poses, before building hair or tangents."""
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    original = head['positions'][first].astype('f8')*1000.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    edges = q.ravel(), np.roll(q, -1, axis=1).ravel()

    def relax(points, region, count, rate=.45):
        # Average only along actual quad edges. The opposed surfaces lie
        # almost on top of one another and must remain independent.
        active = region[edges[0]] > 0.
        i, j = (k[active] for k in edges)
        degree = np.bincount(i, minlength=len(points))
        step = rate*region/np.maximum(1, degree)
        for _ in range(count):
            delta = np.zeros_like(points)
            np.add.at(delta, i, points[j]-points[i])
            points += step[:, None]*delta

    x, y, z = original.T
    local = (_smooth(1616., 1628., y)*_smooth(1652., 1640., y)*
             _smooth(34., 48., z)*_smooth(77., 66., z)*_smooth(66., 73., abs(x)))
    # Use the paired ear charts to tell the two sides of the compressed
    # fold apart. The right-hand lobe sits deeper in the original cage.
    u, v = head['uv'][first].astype('f8').T
    rim = _smooth(.5788, .5728, np.where(x < 0., v, .8049-v)+.00016*(z-60.))
    lobe = _smooth(.675, .626, u)
    cheek = _smooth(.654, .701, u)
    amount = local*np.where(x < 0., .70, 1.80)
    shift = np.zeros_like(original)
    shift[:, 0] = np.sign(x)*amount*(lobe*(.24+1.64*rim)-1.33*cheek)
    shift[:, 1] = amount*lobe*rim*.65
    relax(shift, local, 2)
    points = original+shift
    relax(points, local, 6)

    # Round the rear attachment and free edge of the more folded lobe.
    def distance(xyz):
        return np.linalg.norm(original-xyz, axis=1)

    relax(points, _smooth(12., 2., distance([77., 1640., 46.])), 23, .5)
    relax(points, _smooth(14., 2., distance([80., 1635., 60.])), 8)
    crease = np.minimum(distance([80., 1637.5, 61.8]), distance([77., 1640., 45.6]))
    relax(points, _smooth(9., .2, crease), 10)

    # A single result for each cage vertex, shared by all UV copies.
    position = (points*.001).astype('f4')
    moved = (position != head['positions'][first]).any(1)
    dirty = np.zeros(len(points), dtype=bool)
    dirty[q[moved[q].any(1)]] = True
    normal = head['normals'].copy()
    normal[dirty[ids]] = _normals(points, q)[ids[dirty[ids]]]
    return dict(head, positions=position[ids], normals=normal)
