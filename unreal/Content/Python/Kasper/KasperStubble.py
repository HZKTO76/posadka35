"""Sparse tapered stubble on the actual cheek and chin surface of the P35H head."""
import numpy as np
from KasperCloth import _smooth
from KasperGroom import _unit


def build(head, *, bind=None):
    # Sample by physical surface area. UV seams have no effect on coverage.
    # Keep the original follicles when the throat stretches with a garment.
    # Otherwise even a tiny area change can move every hair on both cheeks.
    source = head if bind is None else bind
    p = source['positions'].astype('f8')*1000.
    f = head['triangles']
    a, b, c = p[f].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    area = np.linalg.norm(cross, axis=1)*.5
    x, y, z = ((a+b+c)/3.).T
    u = abs(x)
    weight = (_smooth(1507., 1542., y)*_smooth(1601.+.29*u, 1578.+.27*u, y)
              *_smooth(85., 123., z)*_smooth(108., 73., u)*_smooth(19., 38., u))
    # Keep the side planes of the cheeks, excluding interior or undercut
    # surfaces, the goatee, lip margins and the lower contact with the shirt.
    density = area*weight*_smooth(.34, .68, cross[:, 2]/(area*2))
    # The back of the oral chart may face forward behind the cheek.
    # Its shape must never seed follicles or change exterior sampling.
    density[(head['source_uv'][f, 1] > .86).any(1)] = 0.
    rng = np.random.default_rng(3544)
    number = 2190
    ids = rng.choice(len(area), number, p=density/density.sum())
    r, t, sweep, length, thick, light = rng.random((6, number))
    q = np.sqrt(r)
    bary = np.column_stack((1.-q, q*(1.-t), q*t))
    root = np.sum(p[f[ids]]*bary[:, :, None], axis=1)
    x, y, z = root.T
    # The goatee covers a tight inward fold. Keep the short hairs on
    # exposed skin rather than letting them grow into its opposite bank.
    exposed = (abs(x) > 36.) | (y > 1574.) | (y < 1544.)
    ids, root, bary = (v[exposed] for v in (ids, root, bary))
    sweep, length, thick, light = (v[exposed] for v in (sweep, length, thick, light))
    n = _unit(cross[ids])
    lift = 0.
    if bind is not None:
        patch = head['positions'].astype('f8')[f[ids]]*1000.
        root = np.sum(patch*bary[:, :, None], axis=1)
        a, b, c = patch.transpose(1, 0, 2)
        fitted = _unit(np.cross(b-a, c-a))
        # Where the fold has bent the skin, sweep the hair away from
        # the facing bank. The unmodified cheeks keep their exact curl.
        lift = .48*_smooth(.01, .25, np.linalg.norm(fitted-n, axis=1))[:, None]
        n = fitted
    number = len(ids)
    x, y, z = root.T
    side = np.sign(x)
    # Hair angles turn toward the jaw line, with a few longer whiskers
    # around the beard. Embed only the very base of each triangular tip.
    fall = np.column_stack((side*(.10+.61*(sweep-.5)), -np.ones(number), .22*np.sin(.24*x)))
    tangent = _unit(fall-n*(fall*n).sum(1, keepdims=True))
    growth = _unit(tangent+n*(.76+.30*light[:, None]+lift))
    span = (.53+.84*length)*(.79+.52*_smooth(68., 28., abs(x)))
    base = root-.035*n
    width = _unit(np.cross(growth, n))*(.044+.028*thick)[:, None]
    tip = base+span[:, None]*growth
    points = np.stack((base-width, base+width, tip), axis=1)
    normal = _unit(n*.85+_unit(np.cross(width, growth))*.15)
    colour = (np.array([28., 14., 8.])*(.68+.94*light[:, None]))[:, None, :]
    rgba = np.full((number, 3, 4), 185, dtype='u1')
    rgba[:, :, :3] = np.rint(colour*np.array([.91, .91, 1.3])[None, :, None])
    return dict(positions=(points*.001).reshape(-1, 3).astype('f4'),
                triangles=np.arange(3*number, dtype='i4').reshape(-1, 3),
                normals=np.repeat(normal.astype('f4'), 3, 0),
                colors=rgba.reshape(-1, 4),
                uv=np.tile(np.array([[0., 0.], [1., 0.], [.5, 1.]], dtype='f4'), (number, 1)),
                joints=np.tile(np.array([4, 0, 0, 0], dtype='u1'), (number*3, 1)),
                weights=np.tile(np.array([255, 0, 0, 0], dtype='u1'), (number*3, 1)),
                surface=ids, barycentric=bary)
