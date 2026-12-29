"""Rest Kasper's hands after KasperRelax, distances in source metres."""
import numpy as np
from KasperStance import _normals, _smooth


def _wrist(body, p):
    """Soften the narrow crease across the carpus, including UV boundaries."""
    old = body['positions']
    band = (body['kind'] == 0) & (old[:, 1] > .754) & (old[:, 1] < 1.044)
    face = body['triangles']
    face = face[band[face].all(1)]
    ids, first, weld = np.unique(old[band], axis=0, return_index=True, return_inverse=True)
    lookup = np.full(len(old), -1)
    lookup[band] = weld.ravel()
    q = p[band][first]
    i, j = lookup[face].ravel(), lookup[np.roll(face, 1, axis=1)].ravel()
    degree = np.maximum(1, np.bincount(i, minlength=len(ids)))
    y = ids[:, 1]
    blend = .255*_smooth(.788, .835, y)*_smooth(.978, .914, y)
    for _ in range(3):
        total = np.zeros_like(q)
        np.add.at(total, i, q[j])
        q += blend[:, None]*(total/degree[:, None]-q)
    p[band] = q[weld.ravel()]


def fit(body, *, hanging=False):
    """Close the four fingers along an arc and oppose the thumb separately."""
    p = body['positions'].astype(np.float64)
    moved = (body['kind'] == 0) & (p[:, 1] < 1.07)
    x, y, z = p[moved].T
    sign = np.sign(x)
    x = abs(x)
    zmid = .118+.019*sign
    # Local axes run across and down the proximal phalanges. Keep the
    # radial offset to avoid squeezing the finger pads flat, then extend
    # tangentially on the last segment. Shorter rays flex on smaller arcs.
    ray = np.clip((z-zmid)/.068, -1., 1.)
    dx, dy = x-(.318+.008*sign-.008*ray), y-(.757+.003*sign+.010*ray**2)
    cs, sn = np.cos(.410), np.sin(.410)
    r, t = cs*dx-sn*dy, -sn*dx-cs*dy
    radius = .090-.009*ray**2+.006*ray
    if hanging:
        # Extend each ray along its original arc before the forearm roll.
        # The shorter ring and little fingers retain a little more curl.
        radius = .185+.008*sign+.019*ray-.02*ray**2
    bend = np.clip(t/radius, 0., 1.26)*_smooth(.783, .759, y)
    tail = t-radius*bend
    dr = (radius+r)*(np.cos(bend)-1.)-tail*np.sin(bend)
    dt = (radius+r)*np.sin(bend)-radius*bend+tail*(np.cos(bend)-1.)
    if hanging:
        # Open the metacarpophalangeal joint before twisting the hand.
        # Blend through the proximal palm instead of rotating the already
        # curled mesh around a line at a single world height.
        extension = (.40-.012*sign)*_smooth(-.028, .014, t)*_smooth(.824, .783, y)
        c, s = np.cos(extension), np.sin(extension)
        cr, ct = r+dr, t+dt
        dr += (c-1.)*cr+s*ct
        dt += (c-1.)*ct-s*cr
    thumb = (_smooth(.343, .267, x)*_smooth(.863, .799, y)*
             _smooth(.760, .782, y)*_smooth(.032, .076, z-zmid))
    x = x+cs*dr-sn*dt+.004*thumb
    h = y-sn*dr-cs*dt-.016*thumb
    z = z-.009*thumb
    # Let extended fingers settle closer together toward the tips.
    z = z-(.155*_smooth(.898, .771, y)+.156*_smooth(.748, .673, y))*(z-zmid)

    # Roll around the forearm axis, distributing the twist up to the elbow.
    angle = (-.866-.053*sign)*_smooth(1.043, .793, y)
    c, s = np.cos(angle), np.sin(angle)
    up = np.maximum(0., y-.861)
    pivot = .315+.005*sign
    dx, dz = x-pivot-.249*up, z-zmid+.34*up
    x = x+(c-1.)*dx-s*dz
    z = z+s*dx+(c-1.)*dz
    # Settle each palm into line with its slightly different forearm.
    down = _smooth(.925, .799, y)
    angle = (.160+.019*sign)*down
    c, s = np.cos(angle), np.sin(angle)
    dx, dy = x-pivot, h-.862
    x = x+(c-1.)*dx+s*dy
    h = h-s*dx+(c-1.)*dy
    angle = (.234+.036*sign)*down
    c, s = np.cos(angle), np.sin(angle)
    dy, dz = h-.862, z-zmid
    h = h+(c-1.)*dy+s*dz
    z = z-s*dy+(c-1.)*dz
    x += .013*_smooth(1.057, .855, y)
    p[moved] = np.column_stack((sign*x, h, z))
    _wrist(body, p)
    p = p.astype(body['positions'].dtype)
    return dict(body, positions=p, normals=_normals(body, p))
