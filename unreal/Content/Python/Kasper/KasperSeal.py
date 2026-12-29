"""Shape the closed P35H eyelids around a shared contact line, in millimetres."""
import numpy as np

from KasperHead import _normals


def strips(quads):
    """Trace the two patches from oriented edges on the original quad cage.

    The seeds are the nasal endpoint and its neighbour on the upper lid.
    Walk through the opposite edge of each regular vertex. UV splits and
    triangles along a quad diagonal must not break a loop.
    """
    following = {(a, b): c for j in range(4)
                 for a, b, c in quads[:, [j, (j+1) % 4, (j+2) % 4]]}

    def straight(a, b):
        return following[following[a, b], b]

    for a, b, direction in ((9438, 2405, 1), (4773, 97, -1)):
        row = [a, b]
        for _ in range(54):
            row.append(straight(*row[-2:]))
        if straight(*row[-2:]) != a:
            raise ValueError('Unknown P35H lid loop')
        # First ring is six steps in from the orbital skin. Ring 13
        # touches its opposite margin. Ring 23 returns into the socket.
        inner = [following[row[(j+direction) % 56], x] for j, x in enumerate(row)]
        grid = np.empty((18, 56), dtype=int)
        grid[0], grid[1] = row, inner
        for j in range(2, len(grid)):
            grid[j] = [straight(x, y) for x, y in zip(grid[j-2], grid[j-1])]
        if len(np.unique(grid)) != grid.size:
            raise ValueError('Folded P35H lid patch')
        yield grid


def _close(points):
    # Two arcs of 28 intervals, with shared endpoints at the canthi.
    lower = -np.arange(29)
    contact = .5*(points[7, :29]+points[7, lower])
    for _ in range(3):
        contact[1:-1] = .25*(contact[:-2]+2.*contact[1:-1]+contact[2:])
    # Redistribute crowded samples at the corners. Round the lateral
    # return away from the bridge, keeping the central line on the globe.
    along = np.arange(29)
    x = contact[:, 0]
    x[:] = .75*x+.25*np.linspace(x[0], x[-1], len(x))
    x -= np.sign(x)*.25*np.maximum((along-23.)/5., 0.)**2
    contact[:, 2] += .31-.30*np.maximum((along-22.)/6., 0.)**2
    # Interpolate each half from the same contact line to the free skin
    # and the inner lining separately. Contact survives float32 encoding.
    for j in range(2, 17):
        end = 1 if j < 7 else 17
        t = (j-7.)/(end-7.)
        points[j, :29] = (1.-t)*contact+t*points[end, :29]
        points[j, lower] = (1.-t)*contact+t*points[end, lower]
    # Clear the outside of the cornea. Taper the correction into both
    # banks and smooth only the lateral fold, holding the seal fixed.
    i = np.arange(len(points))[:, None]
    arc = abs((np.arange(56)+28) % 56-28)
    fall = np.minimum((i+1.)/8., (18.-i)/11.)
    points[:, :, 2] += .9*fall*np.exp(-((arc-19.)/4.2)**2)
    active = (i > 1) & (i < 17) & (i != 7) & (arc >= 24)
    for _ in range(4):
        mean = (points+np.roll(points, 1, 1)+np.roll(points, -1, 1)
                +np.roll(points, 1, 0)+np.roll(points, -1, 0))*.2
        points[active] += .8*(mean-points)[active]
    return points


def fit(head):
    ids = head['source_vertex']
    src, first = np.unique(ids, return_index=True)
    if not np.array_equal(src, np.arange(len(src))):
        raise ValueError('Unknown Kasper head indexing')
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    xyz = head['positions'][first].astype(float)*1000.
    changed = np.zeros(len(xyz), bool)
    for grid, center in zip(strips(q), head['eyes']['centers'], strict=True):
        if np.linalg.norm(xyz[grid]-center*1000., axis=2).max() > 24.:
            raise ValueError('Unexpected closed eye position')
        xyz[grid] = _close(xyz[grid])
        changed[grid] = True
    dirty = changed.copy()
    dirty[q[changed[q].any(1)]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(xyz, q)[ids[dirty[ids]]]
    return dict(head, positions=(xyz[ids]*.001).astype('f4'), normals=normals)
