"""Kasper's cross-body webbing in the fixed red-shirt pose. Millimetres, Y up."""
import numpy as np

from KasperCloth import _shirt

CENTRE = np.array([-21., 1240., 78.])
LONG = np.array([.73, 1., 0.])
LONG /= np.linalg.norm(LONG)
ACROSS = np.array([LONG[1], -LONG[0], 0.])
FORWARD = np.array([0., 0., 1.])


def _unit(v):
    return v/np.linalg.norm(v, axis=-1, keepdims=True)


def _convex(points):
    """A taut strand spans recesses rather than diving into each wrinkle."""
    def half(q):
        stack = []
        for p in q:
            while len(stack) > 1:
                x, y = stack[-1]
                u, v = stack[-2]
                if (x-u)*(p[1]-v) > (y-v)*(p[0]-u):
                    break
                stack.pop()
            stack.append(p)
        return stack[:-1]

    pts = sorted(set(map(tuple, points)))
    return np.array(half(pts)+half(pts[::-1]))


def _support(body):
    # Intersect real triangles with a fan of parallel planes. The strap
    # crosses the torso under the opposite arm, never over the forearm.
    faces = body['triangles']
    tri = body['positions'][faces[_shirt(body)[faces[:, 0]]]].astype(float)*1000.
    tri = (tri-CENTRE)@np.column_stack((LONG, FORWARD, ACROSS))
    tri = tri[(tri[:, :, 2].max(1) > -26) & (tri[:, :, 2].min(1) < 26)]
    a, b = tri.reshape(-1, 3), np.roll(tri, -1, 1).reshape(-1, 3)
    angle = np.arange(1024)*2.*np.pi/1024
    rays = np.column_stack((np.cos(angle), np.sin(angle)))
    radii = []
    for x in np.arange(-25, 26, 2.5):
        mask = (a[:, 2] > x) != (b[:, 2] > x)
        origin, edges = a[mask], b[mask]-a[mask]
        hull = _convex((origin+edges*((x-origin[:, 2])/edges[:, 2])[:, None])[:, :2])
        delta = np.roll(hull, -1, 0)-hull
        n = np.column_stack((delta[:, 1], -delta[:, 0]))
        bound = (n*hull).sum(1)
        if bound.min() <= 0:
            raise ValueError('Open strap support')
        radii.append(1./(rays@(n/bound[:, None]).T).max(1))
    r = np.array(radii)
    # The fitted section has bending stiffness both across and along it.
    for _ in range(4):
        r = .25*(np.roll(r, -1, 1)+2*r+np.roll(r, 1, 1))
        r[1:-1] = .25*(r[:-2]+2*r[1:-1]+r[2:])
    if not 195 < r.min() < r.max() < 480:
        raise ValueError('Unexpected shirt section')
    return rays, r


def _sample(radius, w, index):
    a, b = w/2.5+10, index % radius.shape[1]
    i, j = np.floor(a).astype(int), np.floor(b).astype(int)
    k = (j+1) % radius.shape[1]
    return ((1-b+j)*((1-a+i)*radius[i, j]+(a-i)*radius[i+1, j]) +
            (b-j)*((1-a+i)*radius[i, k]+(a-i)*radius[i+1, k]))


def _path(body, steps):
    rays, r = _support(body)
    ring = rays*r[10, :, None]
    ds = np.linalg.norm(np.roll(ring, -1, 0)-ring, axis=1)
    arc = np.r_[0., ds.cumsum()]
    index = np.interp(np.arange(steps)*arc[-1]/steps, arc, np.arange(len(arc)))
    # Correct for off-axis slope under the band. March width in mm along
    # the support, projecting each step perpendicular to the centreline.
    along = (np.roll(ring, -1, 0)-np.roll(ring, 1, 0))*.5
    across = rays*((r[11]-r[9])/5.)[:, None]
    skew = -(along*across).sum(1)/(along**2).sum(1)
    scale = 1./np.sqrt(1+((across+along*skew[:, None])**2).sum(1))

    def interpolate(v):
        return np.interp(index, np.arange(len(v)), v, period=len(v))[:, None]

    def surface(offset):
        w = interpolate(scale)*offset
        i = index[:, None]+interpolate(skew)*w
        theta = 2*np.pi*i/len(rays)
        outward = np.cos(theta)[..., None]*LONG + np.sin(theta)[..., None]*FORWARD
        return CENTRE + w[..., None]*ACROSS + _sample(r, w, i)[..., None]*outward
    return surface, arc[-1]


def build(body):
    """Closed 42 mm ribbon with a rolled edge, a raised binding and two faces."""
    import KasperWebbing
    repeats, steps = 12, 24
    surface, length = _path(body, repeats*steps)
    if abs(length/(repeats*KasperWebbing.PERIOD_MM)-1) > .07:
        raise ValueError('Strap needs retiling')
    x = np.array([-21., -20.78, -20.13, -19., -17.9, -16.8, -14., -9., -4.5,
                  0., 4.5, 9., 14., 16.8, 17.9, 19., 20.13, 20.78, 21.])
    height = np.array([0, .73, 1.12, 1.18, 1.12, .91, .96, 1., 1.02, 1.03,
                       1.02, 1., .96, .91, 1.12, 1.18, 1.12, .73, 0])
    base = surface(x)
    across = surface(x+.5)-surface(x-.5)
    along = np.roll(base, -1, 0)-np.roll(base, 1, 0)
    outward = _unit(np.cross(along, across))
    outer = base+(2.65+height[:, None])*outward
    inner = base+(2.65-height[:, None])*outward
    strip = np.concatenate((outer, inner[:, -2:0:-1]), axis=1)
    n = _unit(np.cross(np.roll(strip, -1, 0)-np.roll(strip, 1, 0),
                       np.roll(strip, -1, 1)-np.roll(strip, 1, 1)))
    # Duplicate UV borders only. Normals and positions are continuous
    # around both curved edges and between consecutive repeats.
    rows = (np.arange(repeats)[:, None]*steps+np.arange(steps+1)) % len(strip)
    cols = np.array([np.arange(len(x)), np.arange(len(x)-1, 2*len(x)-1) % strip.shape[1]])
    indices = (rows[None, :, :, None]*strip.shape[1]+cols[:, None, None, :])
    count = indices.size
    u = np.broadcast_to(np.linspace(0., 1., steps+1)[:, None], indices.shape)
    v = np.broadcast_to(.5+np.stack((x, -x))[:, None, None, :]/KasperWebbing.WIDTH_MM, indices.shape)
    uv = KasperWebbing.uv(u.ravel(), v.ravel())
    grid = np.arange(count).reshape(indices.shape)
    a, b = grid[:, :, :-1, :-1], grid[:, :, 1:, :-1]
    faces = np.stack((a, b, a+1, a+1, b, b+1), -1).reshape(-1, 3)
    rough = np.broadcast_to(np.where(abs(x) > 17., 148, 177), indices.shape)
    tint = np.zeros((count, 4), 'u1')
    tint[:, 0], tint[:, 3] = rough.ravel(), 255
    ids = indices.ravel()
    return dict(positions=(strip.reshape(-1, 3)[ids]*.001).astype('<f4'),
                normals=n.reshape(-1, 3)[ids].astype('<f4'), uv=uv.astype('<f4'),
                triangles=faces.astype('<i4'), colors=tint,
                joints=np.tile(np.array([2, 0, 0, 0], 'u1'), (count, 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (count, 1)))
