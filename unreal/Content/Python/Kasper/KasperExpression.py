"""Resting lids and brown irises for the red-shirt portrait. Millimetres, Y up."""
import numpy as np

from KasperHead import _normals
from KasperCloth import _smooth as ease


def fit(head, closed):
    """Wrinkle the outer skin in both poses, leaving the shared blink seal intact."""
    src = head['source_vertex']
    first = np.unique(src, return_index=True)[1]
    q = src[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    old = head['positions'][first].astype(float)*1000.
    xyz = old.copy()
    pigment = np.ones(len(old))
    for i, centre in enumerate(head['eyes']['centers'].astype(float)*1000.):
        d = old-centre
        x, y, z = d.T
        out = x*np.sign(centre[0])
        within = ease(19., 12., abs(x))*ease(-4., 7., z)
        # Pull the outer tail up slightly. Hold both canthi and the
        # bridge, working across the UV cut on the original welded cage.
        if not closed:
            zone = within*ease(10., 4., abs(y+1.2))*ease(11.8, 6.8, abs(x))
            # The upper lid rides down while the lower rim rises with
            # the cheek. Use a monotone map even inside the socket.
            close = (.65 if i == 0 else .82)*np.tanh((y+1.26)/2.8)
            skew = (.22+.022*out)*ease(-12., -5., out)
            xyz[:, 1] += zone*(skew-close)
            xyz[:, 2] += zone*(.18+.09*ease(-2., 1., y))
        # Relax the nasal brow, carrying its contact patch and guide
        # roots with the skin. Hold the outer temple and nasal bridge.
        brow = (ease(4., 11., y)*ease(26., 14., y)*ease(6., 14., z)
                *ease(-24., -13., out)*ease(9., -8., out))
        xyz[:, 1] += (1.55-.28*i)*brow
        xyz[:, 2] += .18*brow
        # One continuous palpebral fold, shallow at both ends and
        # released when the eye shuts. No shading painted into the globe.
        crease = y-(5.53-.018*out*out-.065*out+.27*i)
        lateral = within*ease(11.8, 8., abs(x))*ease(2.6, 5., y)
        gain = lateral*(.22 if closed else 1.)
        trough = np.exp(-(crease/.87)**2)
        xyz[:, 2] += gain*(.34*np.exp(-((crease-1.4)/1.22)**2)-.32*trough)
        pigment *= 1.-gain*.19*trough
    dirty = np.zeros(len(old), bool)
    dirty[q[(xyz != old).any(1)[q].any(1)]] = True
    normals = head['normals'].copy()
    normals[dirty[src]] = _normals(xyz, q)[src[dirty[src]]]
    return dict(head, positions=(xyz[src]*.001).astype('<f4'), normals=normals,
                ao=np.rint(head['ao']*pigment[src]).astype('u1'))


def tint(layer, eyes):
    """Retain globe topology, the source iris hue, gaze axes and dynamic specular."""
    colors = layer['colors'].astype(float)
    for i, center in enumerate(eyes['centers']):
        mask = layer['joints'][:, 0] == 25+i
        xyz = (layer['positions'][mask].astype(float)-center)*1000.
        axis = layer['normals'][mask][0]
        radius = np.linalg.norm(np.cross(xyz, axis), axis=1)
        x, y, _ = xyz.T
        phase = np.arctan2(y, x)
        white = ease(5.8, 6.25, radius)
        rim = ease(6., 5.39, radius)*ease(4.3, 5.4, radius)
        pupil = ease(2.98, 2.48, radius)
        # The warm limbus runs into a darker brown iris. Keep a narrow
        # copper ring inside it and the black aperture in the centre.
        fibre = np.cos(31.*phase+.36*radius+.7*i)*np.sin(4.1*radius+phase)
        brown = .54+.09*fibre+.13*np.exp(-((radius-3.2)/.32)**2)
        rgb = colors[mask, :3]
        iris = np.maximum(1., rgb*brown[:, None]*[1.12, .92, .78])
        iris *= 1.-.34*rim[:, None]
        iris += (1.-iris)*pupil[:, None]
        # The strongest blood supply is at the canthi, not at the limbus.
        corners = ease(6.3, 12., abs(x))
        clear = rgb*(.74-.21*corners[:, None])*[1., .96, .93]
        colors[mask, :3] = iris+(clear-iris)*white[:, None]
        colors[mask, 3] = 29.+31.*ease(5.8, 8., radius)+9.*corners
    return dict(layer, colors=np.rint(np.clip(colors, 0., 255.)).astype('u1'))


def _distance(points, center):
    """Minimum distance to a root moving linearly between the two P35H poses."""
    u = points[:, 0]-center
    velocity = points[:, 1]-points[:, 0]
    t = -(u*velocity).sum(1)/np.maximum((velocity*velocity).sum(1), 1.e-10)
    return np.linalg.norm(u+velocity*t.clip(0., 1.)[:, None], axis=1)


def seat(opened, closed):
    """Plant the lashes on the lid, above the swept cornea, in millimetres."""
    guide = opened['hair']['lash']
    tri = opened['triangles']
    skin = np.stack([h['positions'] for h in (opened, closed)], axis=1).astype(float)*1000.
    index, bary = guide['triangle'].copy(), guide['barycentric'].copy()
    roots = np.einsum('ijkl,ij->ikl', skin[tri[index]], bary)
    centers = opened['eyes']['centers'].astype(float)*1000.
    front = opened['eyes']['front_z']*1000.
    # Sample strictly inside triangles. Use the SAME barycentric anchor
    # throughout the blink. No floating hair, pose-specific offsets or
    # SciPy dependency in the UE content build.
    grid = 8
    samples = np.array([(i, j, grid-i-j) for i in range(grid+1) for j in range(grid+1-i)])
    samples = (samples+.25)/(grid+.75)
    for side, c in enumerate(centers):
        limit = front[side]-c[2]+.10
        affected = np.flatnonzero(_distance(roots, c) < limit)
        x, y, z = (skin[:, 0]-c).T
        near = (abs(x) < 16.) & (abs(y) < 8.) & (z > 4.)
        pool = np.flatnonzero(near[tri].all(1))
        patch = np.einsum('ijkl,mj->imkl', skin[tri[pool]], samples).reshape(-1, 2, 3)
        valid = np.flatnonzero(_distance(patch, c) >= limit)
        order = valid[np.argsort(patch[valid, 0, 0], kind='stable')]
        sorted_x = patch[order, 0, 0]
        used = np.zeros(len(patch), bool)
        for i in affected:
            first, last = np.searchsorted(sorted_x, roots[i, 0, 0]+np.array([-2., 2.]))
            ids = order[first:last]
            ids = ids[~used[ids]]
            delta = patch[ids]-roots[i]
            # Prefer a short move towards the outside of the same lid,
            # retaining the distribution along the margin at both ends.
            sign = 1. if guide['tint'][i] > .6 else -1.
            score = (delta**2*[3., 1., .38]).sum((1, 2))
            score += 20.*np.maximum(0., -sign*delta[:, 0, 1]-.06)
            if not len(score) or score.min() > 18.:
                raise ValueError('Cannot seat an eyelash on the lid')
            best = ids[score.argmin()]
            used[best] = True
            index[i] = pool[best//len(samples)]
            bary[i] = samples[best % len(samples)]
    lash = dict(guide, triangle=index, barycentric=bary)
    return tuple(dict(h, hair=dict(h['hair'], lash=lash)) for h in (opened, closed))
