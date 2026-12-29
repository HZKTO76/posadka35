"""Kasper's relaxed standing posture. All distances are in source metres."""
import numpy as np


def _smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def _normals(body, posed):
    tri = body['triangles']
    old = body['positions']
    normals = body['normals'].copy()
    # A UV split is smooth only if the source normals also match.
    _, weld = np.unique(np.column_stack((old, normals, body['kind'])),
                        axis=0, return_inverse=True)
    weld = weld.ravel()
    a, b, c = posed[tri].astype(np.float64).transpose(1, 0, 2)
    area = np.cross(b-a, c-a)
    summed = np.zeros_like(old, dtype=np.float64)
    np.add.at(summed, weld[tri].ravel(), np.repeat(area, 3, axis=0))
    changed = np.any(posed != old, axis=1)[tri].any(axis=1)
    # Preserve normals at the neck seam, whose other faces belong to the head.
    dirty = np.isin(weld, weld[tri[changed]])
    v = summed[weld[dirty]]
    length = np.linalg.norm(v, axis=1)
    if not (length > 1.e-12).all():
        raise ValueError('Undefined normal in stance')
    normals[dirty] = v / length[:, None]
    return normals


def _sleeves(body, posed):
    """Relax the compressed folds of the original armpits across UV splits."""
    _, first, weld = np.unique(np.column_stack((body['positions'], body['kind'])),
                               axis=0, return_index=True, return_inverse=True)
    weld = weld.ravel()
    t = weld[body['triangles']]
    sides = np.column_stack((t.ravel(), np.roll(t, -1, axis=1).ravel()))
    edges = np.unique(np.sort(sides, axis=1), axis=0)
    i, j = np.vstack((edges, edges[:, ::-1])).T
    degree = np.bincount(i)
    q = posed[first]
    x, y = abs(q[:, 0]), q[:, 1]
    influence = ((body['kind'][first] == 1)*_smooth(.16, .25, x)*_smooth(.40, .35, x)
                 *_smooth(1.17, 1.22, y)*_smooth(1.37, 1.30, y))
    for _ in range(4):
        total = np.zeros_like(q)
        np.add.at(total, i, q[j])
        q += .45*influence[:, None]*(total/degree[:, None]-q)
    return q[weld]


def fit(body):
    """Return a new body with arms resting outside the shirt, ready to bake."""
    old = body['positions'].astype(np.float64)
    posed = old.copy()

    def weight(ids):
        return (body['weights']*np.isin(body['joints'], ids)).sum(axis=1)/255.

    for side, ids in [(1., (5, 6, 7, 8, 21, 23)), (-1., (9, 10, 11, 12, 22, 24))]:
        upper = weight(ids)
        # Ignore tiny clavicle influences on the centre of the breast and neck.
        upper = _smooth(.02, .96, upper)
        # Ease the rotation over the bend. The quantized elbow weights fold
        # skin in on itself at this angle. Runtime weights remain unchanged.
        lower = np.minimum(upper, _smooth(1.1933, .9933, old[:, 1]))
        x, y, z = old.T
        x = side*x
        sx, sy, sz = .2091, 1.3833, -.005
        elbow = sy-.29
        # The two hands have slightly different centres. Transition smoothly
        # from the cuff into the fuller forearm, wrist and palm.
        distal = _smooth(.83, .73, y)
        wrist = _smooth(1.08, .87, y)
        girth = _smooth(1.195, 1.09, y)*(.27+.19*wrist-.06*distal)
        axis = .215+.005*side-.020*distal
        x1 = x+girth*(x-axis)
        z1 = z+(girth-.19*distal)*(z-.009)
        # Abduct the upper arm and allow for shoulder breadth. A little
        # lateral compression of the upper arm where it meets the rib cage.
        spread, shift = .44, .108
        compression = .046*_smooth(.22, .109, x)*_smooth(1.10, 1.23, y)
        cs, sn = np.cos(spread), np.sin(spread)
        ux = sx+shift+cs*(x1-sx)-sn*(y-sy)+compression
        uy = sy+sn*(x1-sx)+cs*(y-sy)
        # Relax elbows so that hands rest down and slightly in front.
        inward, bend = -.29, -.26
        cf, sf = np.cos(inward), np.sin(inward)
        ey = np.cos(bend)*(y-elbow)-np.sin(bend)*(z1-sz)
        fz = sz+np.sin(bend)*(y-elbow)+np.cos(bend)*(z1-sz)
        fx = sx+shift+.29*sn+cf*(x1-sx)-sf*ey
        fy = sy-.29*cs+sf*(x1-sx)+cf*ey
        posed[:, 0] += side*(upper*(ux-x)+lower*(fx-ux))
        posed[:, 1] += upper*(uy-y)+lower*(fy-uy)
        posed[:, 2] += upper*(z1-z)+lower*(fz-z1)
    # Let the soft tissue and shirt along the flanks compress together.
    # Fade the displacement across the front and above the trouser belt.
    x, y, z = posed.T
    reach = (.036+.021*_smooth(1.08, 1.31, y)+.027*_smooth(1.05, .9, y)
             -.018*_smooth(.91, .815, y)+.022*_smooth(.80, .73, y))
    front = _smooth(.03, .14, z)*_smooth(.39, .29, abs(x))*_smooth(.94, 1.04, y)
    contact = _smooth(.14, .365, abs(x))*(1.-front)
    layer = np.maximum((body['kind'] == 0).astype(float), _smooth(.82, 1.01, y))
    posed[:, 0] -= np.sign(x)*reach*contact*layer
    # Keep the cut edge of the neck exactly aligned with the separate head.
    neck = (body['kind'] == 0) & (old[:, 1] > 1.34)
    posed[neck] = old[neck]
    posed = _sleeves(body, posed).astype(body['positions'].dtype)
    return dict(body, positions=posed, normals=_normals(body, posed))
