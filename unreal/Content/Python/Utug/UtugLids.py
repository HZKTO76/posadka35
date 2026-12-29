"""Fit the paired margins of Utug's eyelids before attaching the lash guides."""
import numpy as np

import KasperGroom
from KasperHead import _normals


def _rings(quads):
    """Walk around each 56-point lid, then across the folds on both sides."""
    # Each directed edge of the source cage selects one incident quad.
    a, b, c, d = np.concatenate([np.roll(quads, k, axis=1) for k in range(4)]).T
    stride = int(quads.max())+1
    order = np.argsort(a*stride+b)
    keys = (a*stride+b)[order]

    def opposite(i, j):
        ix = np.searchsorted(keys, i*stride+j)
        if np.any(ix >= len(order)) or not np.all(keys[ix] == i*stride+j):
            raise ValueError('Unexpected witness eyelid topology')
        return d[order[ix]], c[order[ix]]

    def rows(edge):
        result = [edge]
        for _ in range(12):
            edge = opposite(edge, np.roll(edge, -1))[0]
            result.append(edge)
        return np.array(result)

    # Consecutive original upper margin vertices, towards the temples.
    for side, start in enumerate(((15695, 9161), (13459, 4496))):
        loop = list(start)
        for _ in range(54):
            adjacent = opposite(loop[-2], loop[-1])[1]
            loop.append(opposite(adjacent, loop[-1])[1])
        border = np.asarray(loop)
        grid = np.vstack((rows(border)[:0:-1], rows(border[::-1])[:, ::-1]))
        if np.unique(grid).size != grid.size:
            raise ValueError('Overlapping witness eyelid rings')
        yield grid if side == 0 else grid[::-1]


def _close(opened, centre, radius):
    # Millimetres. Match upper and lower margins at the two canthi and
    # across the entire aperture. Take more of the travel on the upper lid.
    j = np.arange(29)
    upper, lower = (13-j) % 56, 13+j
    rim = opened[12]
    seam = .5*(rim[upper]+rim[lower])
    seam[:, 1] += .22*(rim[lower, 1]-rim[upper, 1])
    distance2 = ((seam[:, :2]-centre[:2])**2).sum(1)
    seam[:, 2] = np.maximum(seam[:, 2], centre[2]+np.sqrt(np.maximum(0., (radius+1.)**2-distance2)))
    seam[1:-1] = .25*(seam[:-2]+2.*seam[1:-1]+seam[2:])
    # Very dense orbital corners otherwise bunch up late in the blink.
    seam[:5] = np.linspace(seam[0], seam[5], 6)[:5]
    seam[-5:] = np.linspace(seam[-6], seam[-1], 6)[1:]
    move = np.zeros_like(rim)
    move[upper], move[lower] = seam-rim[upper], seam-rim[lower]
    # Fall off towards the brow and inner socket, fixing the outermost rows.
    weight = np.array([0., .10, .23, .47, .70, .80, .87, .92, .95, .975, .987, .995, 1.,
                       .99, .97, .94, .91, .88, .83, .76, .62, .41, .24, .10, 0.])
    closed = opened+weight[:, None, None]*move
    closed[12, upper] = closed[12, lower] = seam
    # Round the tissue away from contact, leaving the common line fixed.
    taper = np.minimum(1., np.minimum(j, 28-j)/3.)
    for row in range(5, 20):
        u = abs(row-12)
        mid = .5*(closed[row, upper]+closed[row, lower])
        half = .5*(closed[row, upper]-closed[row, lower])
        half[:, 1] = np.maximum(half[:, 1], (.13*u+.015*u*u)*taper)
        half[:, (0, 2)] *= (u/8.)**2
        closed[row, upper], closed[row, lower] = mid+half, mid-half
    for _ in range(5):
        inner = closed[1:-1]
        mean = .25*(closed[2:]+closed[:-2]+np.roll(inner, 1, 1)+np.roll(inner, -1, 1))
        mean[11] = closed[12]
        inner += .48*(mean-inner)
    return closed


def fit(head):
    """Rebuild the blink on the shared cage, preserving its UV and bone splits."""
    ids = head['source_vertex']
    unique, first = np.unique(ids, return_index=True)
    if not np.array_equal(unique, np.arange(len(unique))):
        raise ValueError('Unexpected Utug vertex order')
    quads = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    opened = head['positions'][first].astype(float)*1000.
    closed = opened.copy()
    centres = head['eyes']['centers'].astype(float)*1000.
    radii = head['eyes']['radii'].astype(float)*1000.
    for grid, centre, radius in zip(_rings(quads), centres, radii, strict=True):
        if np.linalg.norm(opened[grid[12]]-centre, axis=1).max() > 22.:
            raise ValueError('Unexpected witness eyelid location')
        # Release the pinched inner fold of the squint, behind the visible rim.
        fold = grid[13:18, 46:53]
        for _ in range(8):
            mean = .5*(opened[grid[12:17, 46:53]]+opened[grid[14:19, 46:53]])
            opened[fold] += .32*(mean-opened[fold])
        closed[grid] = _close(opened[grid], centre, radius)

    def updated(source, xyz):
        points = (xyz*.001).astype('f4')
        moved = np.any(points != source['positions'][first], axis=1)
        dirty = np.zeros(len(first), dtype=bool)
        dirty[quads[moved[quads].any(1)]] = True
        normals = source['normals'].copy()
        normals[dirty[ids]] = _normals(points.astype(float), quads)[ids[dirty[ids]]]
        return dict(source, positions=points[ids], normals=normals)

    return updated(head, opened), updated(head, closed)


def lash_pair(head, lid, globe):
    """Clear both edges of Utug's lash ribbons over the lid and the cornea."""
    first, last = KasperGroom.lash_pair(head, lid)
    a, b = (x['positions'].reshape(-1, 3, 2, 3) for x in (first, last))
    delta = np.zeros(len(a))
    # The narrow opening sweeps past the tips very early in this blink.
    # Densify the envelope there and apply the same lift to both poses.
    for t in (0., 1./32, 2./32, 3./32, .125, .1875, .25, .5, .75, 1.):
        face = dict(head, positions=(1.-t)*head['positions']+t*lid['positions'])
        edges = ((1.-t)*a+t*b).transpose(0, 2, 1, 3).reshape(-1, 3, 3)
        for surface in (face, globe):
            extra = KasperGroom._lash_clearance(surface, edges).reshape(-1, 2).max(1)
            delta = np.maximum(delta, extra)
    for pose in (a, b):
        pose[:, 1:, :, 2] += delta[:, None, None]
    return first, last
