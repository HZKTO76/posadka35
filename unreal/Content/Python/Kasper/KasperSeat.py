"""Optional seated pose for the grey jersey. Keep the P35H head and its animation unchanged."""
import struct
import zlib

import numpy as np

from KasperCloth import _shirt, _smooth as ease
from KasperStance import _normals


def fit(body):
    import KasperForearms
    import KasperLap
    posed = compress(KasperForearms.fit(KasperLap.fit(body)))
    return _knuckles(posed)


def _knuckles(body, *, weld=False):
    # The area-weighted skin normals can turn behind narrow facets where
    # the fingers curl. Give the small facets a lower bound on influence.
    hands = (body['kind'] == 0) & (body['uv'][:, 0]*2240. < 410.)
    tri = body['triangles']
    f = tri[hands[tri].all(1)]
    if weld:
        # A UV cut can split a knuckle into two vertices. Correct their
        # shared geometric normal once, keeping independent UV tangents.
        _, first, group = np.unique(body['positions'][hands], axis=0,
                                    return_index=True, return_inverse=True)
        source = np.arange(len(hands))
        source[hands] = np.flatnonzero(hands)[first[group.ravel()]]
        f = source[f]
    a, b, c = body['positions'][f].astype(float).transpose(1, 0, 2)
    face = np.cross(b-a, c-a)
    face /= np.linalg.norm(face, axis=1)[:, None]
    n = body['normals'].copy()
    for _ in range(4):
        dot = (face[:, None]*n[f]).sum(2)
        rows, cols = np.where(dot < .05)
        if not len(rows):
            break
        idx = f[rows, cols]
        np.add.at(n, idx, face[rows]*(.07-dot[rows, cols])[:, None])
        n[idx] /= np.linalg.norm(n[idx], axis=1)[:, None]
    return dict(body, normals=n[source] if weld else n)


def encode(body, posed, pack, *, standing=False):
    if standing:
        # Refresh the fingerprint against the exported rest mesh, but
        # keep the independently fitted lap, fingers and elbow frames.
        import KasperHang
        body = KasperHang.fit(body)
    for key in ('uv', 'triangles', 'weights', 'colors', 'joints', 'kind'):
        if not np.array_equal(body[key], posed[key]):
            raise ValueError('Seated pose changed '+key)
    # P35H v2 Body has no animation keys. Fingerprint the full set of bind
    # vertices and indices so old poses cannot be used with a different bake.
    base, info = pack('Body', body)
    changed, _ = pack('Body', posed)
    count = info['vertices']
    frames = np.frombuffer(changed, 'u1', 60*count, offset=12).reshape(count, 60)[:, :40].tobytes()
    return struct.pack('<4sIIII', b'P35S', 1, count, zlib.adler32(base[12:]), zlib.adler32(frames))+frames


def compress(body):
    """Settle the front of the shirt against the abdomen, in millimetres."""
    p = body['positions']
    active = _shirt(body)
    x, y, z = p[active].astype(float).T*1000.
    side = abs(x)
    # Do not drag the neckband or pull the side seams through the upper arm.
    forward = ease(132., 211., z)*ease(268., 195., side)
    gather = forward*ease(1465., 1320., y)*ease(897., 1080., y)
    upper = np.exp(-((y-1341.)/102.)**2)
    hip = np.exp(-((y-1095.)/168.)**2)
    lifted = gather*(15.+9.*upper)
    projection = gather*(11.+19.*upper+20.*hip)
    spread = gather*(.072+.061*hip)*x
    # The front of the upper roll faces downwards. Its trailing edge dips
    # lower on the near side, with two progressively shorter returns.
    across = x+spread
    level = y+lifted
    d = level-1377.+.055*across+.00058*across**2+2.8*np.sin(.019*x+.3)

    def bend(a, w):
        return .78*np.exp(-((a-1.32*w)/(1.24*w))**2)-np.exp(-(a/w)**2)

    tuck = 15.2*bend(d, 9.)+5.8*bend(d+21.-.019*x, 9.8)*ease(217., 27., x)
    guide = level-1280.-.00032*across**2+.062*x+3.1*np.sin(.023*x)
    line = 4.2*bend(guide, 10.)*ease(-135., 96., x)
    line += 4.9*bend(guide+24.-.07*x, 8.)*ease(121., -73., x)
    # Below the chest the roll broadens over the lap. Avoid parallel ridges.
    lap = level-1053.-.00097*x*x-.088*x
    line += 6.1*bend(lap, 13.)*ease(165., 30., x)
    line += 5.1*bend(lap-44.+.175*x, 11.)*ease(-35., 160., x)
    # Narrow creases enter from the near armhole, where material gathers
    # over the shoulder. They peter out before reaching the sternum.
    lift = level-1389.+.46*(220.-side)-.0007*(220.-side)**2
    fan = ease(46., 168., side)*ease(1412., 1390., level)
    fan *= ease(1246., 1303., level)
    fan *= (3.2*bend(lift+.025*x, 8.7)+3.6*bend(lift+27.-.044*x, 8.3)
            +2.1*bend(lift+58.+.035*x, 10.))
    projection += gather*(tuck+line+fan)
    q = p.copy()
    q[active] = p[active]+.001*np.column_stack((spread, lifted, projection))
    return dict(body, positions=q, normals=_normals(body, q))
