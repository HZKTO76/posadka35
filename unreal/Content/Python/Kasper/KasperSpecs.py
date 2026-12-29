"""Optional Kasper glasses layer for P35H v2. Original geometry based on
the user's grey-shirt view. Dimensions estimated against Kasper's own
head, in millimetres until packing. Y up, Z forward. No photo or baked
reflection. The existing opaque UE material uses A for roughness.
"""
import numpy as np

GOLD = (188, 119, 49, 54)
_LENS = (5, 4, 6, 20)
_TIP = (6, 4, 4, 76)
_PAD = (122, 83, 49, 86)
SCREW = (114, 73, 35, 84)


def _unit(v):
    length = np.linalg.norm(v, axis=-1, keepdims=True)
    if not np.all(length > 1.e-10):
        raise ValueError('Collapsed Kasper glasses')
    return v/length


def _spline(points, steps, loop=False):
    """Catmull-Rom in screen-space profile order or along a temple."""
    p = np.asarray(points, dtype=float)
    path = np.vstack((p[-1], p, p[:2])) if loop else np.vstack((2*p[0]-p[1], p, 2*p[-1]-p[-2]))
    a, b, c, d = (path[i:i+len(path)-3, None, :] for i in range(4))
    t = np.arange(steps)[None, :, None]/steps
    curve = b + .5*t*(c-a + t*(2*a-5*b+4*c-d + t*(-a+3*b-3*c+d)))
    result = curve.reshape(-1, p.shape[1])
    return result if loop else np.vstack((result, p[-1]))


def _surface(rings, color, caps=None):
    """Closed, shared-index surface. Auto-orient after reflection."""
    rows, n, _ = rings.shape
    p = rings.reshape(-1, 3)
    a = np.arange(rows*n).reshape(rows, n)
    b = np.roll(a, -1, 1)
    c, d = np.roll(a, -1, 0), np.roll(b, -1, 0)
    triangles = np.stack((a, b, d, d, c, a), axis=2)
    if caps is None:
        f = triangles.reshape(-1, 3)
    else:
        f = np.vstack((triangles[:-1].reshape(-1, 3),
                       np.column_stack((b[0], a[0], np.full(n, len(p)))),
                       np.column_stack((a[-1], b[-1], np.full(n, len(p)+1)))))
        p = np.vstack((p, caps))
    x, y, z = p[f].transpose(1, 0, 2)
    if np.sum(np.cross(y-x, z-x)*(x-p.mean(0))) < 0:
        f = f[:, ::-1]
    return p, f, color


def _wire(path, width, height, up, color=GOLD, loop=False, sides=12):
    """Elliptic tube, width measured along the projected up vector."""
    path = np.asarray(path)
    tangent = _unit(np.roll(path, -1, 0) - np.roll(path, 1, 0)) if loop else _unit(np.gradient(path, axis=0))
    b = _unit(np.cross(tangent, up))
    a = np.cross(b, tangent)
    phi = np.arange(sides)*2*np.pi/sides
    rings = path[:, None] + (.5*width*np.cos(phi))[:, None]*a[:, None] + (.5*height*np.sin(phi))[:, None]*b[:, None]
    return _surface(rings, color, None if loop else path[[0, -1]])


def _pad(side):
    # Independent contact distances on opposite sides of the nose bridge.
    n = _unit(np.array([.82, .43, .43]))
    b = _unit(np.cross(n, [-.20, 1., -.30]))
    a = np.cross(b, n)
    centre = np.array([9.8, -5.2, 160.28] if side > 0 else [9.8, -5.34, 157.73])
    theta = np.arange(16)[:, None]*(2*np.pi/16)
    phi = np.arange(1, 10)[:, None, None]*(np.pi/10)
    rings = centre + np.cos(phi)*n*1.17 + np.sin(phi)*(a*6.1*np.cos(theta) + b*3.18*np.sin(theta))
    return _surface(rings, _PAD, [centre+1.17*n, centre-1.17*n]), centre+n


def _half(side):
    # Slight flat at the brow, eased upper corners, rising lower edge.
    outline = _spline([[9, 5], [11.5, 12.5], [19, 16.6], [33, 17.6],
                       [48, 18.4], [58, 17.5], [62, 13.7], [62.2, 4.5],
                       [58.6, -6.7], [48.6, -16.3], [36, -21.1], [23.8, -20.2],
                       [16.3, -15.7], [11, -7.6]], 6, True)
    def lens(t, thickness):
        x, y = ([35., -.3]+t*(outline-[35., -.3])).T
        z = 172.1 + .11*y - .0039*x*x - .00325*y*y - .0021*(x-33)**2
        return np.column_stack((x, y, z+thickness))

    # Closed meniscus with rolled edge inside the rim.
    rings = [lens(t, .69) for t in np.arange(1, 7)/6]
    rings.append(lens(1.007, 0))
    rings.extend(lens(t, -.69) for t in np.arange(6, 0, -1)/6)
    yield 'lens', _surface(np.array(rings), _LENS, [lens(0, z)[0] for z in (.69, -.69)])
    yield 'rim', _wire(lens(1.015, 0), 2.05, 1.28, [0, 0, 1], loop=True)
    pad, attach = _pad(side)
    yield 'pad', pad
    yield 'prong', _wire(_spline([[9.1, 1.5, 170.6], [10.4, 1.1, 166],
                                 [11.85, -.4, 162.5],
                                 [12.45, -2., attach[2]+1.4], [12.1, -3.95, attach[2]+.2], attach], 4),
                         1.13, 1.13, [1, 0, 0])
    yield 'hinge', _wire(_spline([[62.5, 9, 156.1], [67, 9, 154.7], [69.8, 9, 152.7],
                                 [70.5, 9, 148.3]], 4), 3.2, 2.1, [0, 1, 0])
    yield 'pin', _wire([[70.6, 7.1, 149.3], [70.6, 10.9, 149.3]], 2.8, 2.8, [1, 0, 0], sides=16)
    yield 'screw', _wire([[70.6, 10.85, 149.3], [70.6, 11.12, 149.3]], 1.95, 1.95,
                         [1, 0, 0], SCREW, sides=16)
    yield 'arm', _wire(_spline([[70.5, 9, 149.2], [71.2, 9, 139.2], [73.4, 10.1, 115],
                               [75.8, 12.8, 90], [76.7, 14., 78]], 3), 1.95, 1.48, [0, 1, 0])
    yield 'tip', _wire(_spline([[76.5, 14., 79], [77.06, 14.84, 65], [77.61, 14.98, 56],
                               [77.1, 13.37, 49.5], [75.5, 7.8, 43], [73., -3.6, 37],
                               [71.7, -13.5, 33], [72.3, -20.5, 31]], 5),
                       2.6, 3.45, [1, 0, 0], _TIP)


def _parts(head):
    centres = np.asarray(head['eyes']['centers'], dtype='f8')*1000
    if centres.shape != (2, 3) or not np.allclose(centres, [[26.212, 1660.09, 134.48],
                                                           [-27.009, 1660.527, 133.776]], atol=.01, rtol=0):
        raise ValueError('Glasses fitted to Kasper bind frame only')
    pivot = [0, centres[:, 1].mean(), 0]
    bridge = _spline([[-9.7, 4.3, 171.05], [-6., 6.35, 172.8], [0, 7.2, 173.1],
                      [6., 6.35, 172.8], [9.7, 4.3, 171.05]], 5)
    p, f, color = _wire(bridge, 1.97, 1.82, [0, 1, 0])
    yield 'bridge', p+pivot, f, color
    for side in [1, -1]:
        for name, (p, f, color) in _half(side):
            yield name, p*[side, 1, 1]+pivot, f if side > 0 else f[:, ::-1], color


def build(head):
    """One optional rigid Glasses section, joint 4. Coordinates in metres."""
    return assemble(_parts(head))


def assemble(parts):
    """Pack closed frame and lens surfaces in millimetres as a rigid P35H section."""
    vertices, faces, colors = [], [], []
    start = 0
    for _, p, f, color in parts:
        vertices.append(p)
        faces.append(f+start)
        colors.append(np.tile(color, (len(p), 1)))
        start += len(p)
    xyz, tri = np.vstack(vertices), np.vstack(faces).astype('<i4')
    a, b, c = xyz[tri].transpose(1, 0, 2)
    face = _unit(np.cross(b-a, c-a))
    normals = np.zeros_like(xyz)
    for i in range(3):
        u = xyz[tri[:, i]]
        v = _unit(xyz[tri[:, (i+1)%3]]-u)
        w = _unit(xyz[tri[:, (i+2)%3]]-u)
        angle = np.arccos((v*w).sum(1).clip(-1, 1))
        np.add.at(normals, tri[:, i], angle[:, None]*face)
    # No sampled maps in the glass layer. Oblique projection supports
    # the P35H tangent generator on both the lenses and the temples.
    uv = (xyz-[0, 1660, 108]) @ np.array([[1., -.23], [.12, 1.], [.41, .37]])/240+.5
    return dict(positions=(xyz*.001).astype('<f4'), normals=_unit(normals).astype('<f4'),
                triangles=tri, uv=uv.astype('<f4'), colors=np.vstack(colors).astype('u1'),
                joints=np.tile(np.array([4, 0, 0, 0], 'u1'), (start, 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (start, 1)))
