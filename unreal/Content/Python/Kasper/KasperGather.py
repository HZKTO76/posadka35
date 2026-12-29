"""Additional jersey compression on Kasper's standing, strap-free grey shirt."""
import numpy as np

from KasperCloth import _shirt, _smooth as ease
from KasperStance import _normals


def _fold(d, width):
    # The top layer laps over a narrower shadow line. Fade into the
    # longer, lower roll of cloth without a hard crease at either edge.
    return (np.exp(-((d+1.17*width)/(1.34*width))**2)
            -.86*np.exp(-((d-.38*width)/(.91*width))**2))


def _folds(x, y, z):
    """Additional front depth in mm. All inputs are local coordinates in mm."""
    side = abs(x)
    # Follow the existing curved under-bust fold in KasperShirt. Pull one
    # end lower and carry the return over the fuller part of the abdomen.
    under = y-1191.-.00091*x*x-6.*np.sin(.018*x+.7)
    band = ease(158., 250., z)*ease(286., 210., side)*ease(1080., 1130., y)*ease(1280., 1254., y)
    hem = under+40.+.075*x-4.*np.sin(.013*x)
    depth = band*(5.05*_fold(under-1.5+.022*x, 14.)
                  +3.85*_fold(hem, 11.)*ease(243., 131., x)
                  +3.3*_fold(hem+30.-.16*x, 12.)*ease(-58., 117., x))

    # Two fans run from the armholes. Their ends, curvature and direction
    # follow the unequal heights of his relaxed arms and die out separately.
    reach = 253.-side
    high = y-1376.-.046*x+reach*(.35+.00037*x-.00056*reach)
    low = y-1307.-.036*x+reach*(.565-.00034*x-.00096*reach)
    crease = ease(99., 162., z)*ease(263., 211., side)*ease(12., 172., side)
    crease *= ease(1208., 1246., y)*ease(1414., 1383., y)
    depth += crease*(4.25*_fold(high, 12.5)+3.15*_fold(high+26.-.065*reach, 9.)
                     +4.05*_fold(low, 12.8))

    # Fold the front of each sleeve above the double-needle hem. Preserve
    # ease over the upper arm by raising the crests clear of the skin.
    u = side-268.
    arm = y-1298.-.055*x-u*(.73-.00035*x-.0022*u)+.11*(z-103.)
    sleeve = ease(236., 279., side)*ease(23., 85., z)
    sleeve *= ease(1251., 1282., y-.05*x)*ease(1408., 1363., y)
    depth += sleeve*(2.3+3.15*_fold(arm, 12.5)+2.25*_fold(arm-34.+.105*u, 10.5))
    return depth


def fit(body):
    """Apply after all edge turns, before skin layout, only without the strap."""
    p = body['positions']
    active = _shirt(body)
    xyz = p[active].astype(float)*1000.
    q = p.copy()
    depth = np.zeros(len(p))
    depth[active] = _folds(*xyz.T)
    # Let tension spread along the cloth, including across UV seams.
    # Smooth only the added motion, keeping the old fit and bindings.
    _, weld = np.unique(p, axis=0, return_inverse=True)
    weld = weld.ravel()
    tri = body['triangles']
    i, j = tri.ravel(), np.roll(tri, 1, axis=1).ravel()
    keep = depth[i] != 0.
    i, j = i[keep], j[keep]
    a = weld[i]
    w = 1./np.linalg.norm(p[i]-p[j], axis=1)
    weight = np.bincount(a, weights=w, minlength=len(p))
    moving = np.flatnonzero(depth)
    k = weld[moving]
    for _ in range(3):
        change = np.bincount(a, weights=w*(depth[j]-depth[i]), minlength=len(p))
        depth[moving] += .52*change[k]/weight[k]
    q[active, 2] += .001*depth[active]
    return dict(body, positions=q, normals=_normals(body, q))
