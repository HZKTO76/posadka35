"""Polished black beads on elastic for Kasper's standing mirror portrait.

Work in millimetres. The right wrist is on the left of the reference (-X).
The optional outfit carries this rigid accessory in the P35H Detail material.
"""
import numpy as np

from KasperChain import _hit, _unit


COUNT = 32
SIDES = 18
CORD_SIDES = 10


def _seat(body):
    # Centre the band on the forearm side of the carpus. The garment has
    # arm weights as well, so use only skin at the two articulation rings.
    p = body['positions'].astype(float)*1000.
    skin = body['kind'] == 0

    def ring(joint):
        weight = ((body['joints'] == joint)*body['weights']).sum(1)
        return skin & (weight > 67)

    arm = ring(10)
    elbow, wrist = arm & ring(9), arm & ring(11)
    if not elbow.any() or not wrist.any():
        raise ValueError('Missing right wrist or elbow')
    pivot = p[wrist].mean(0)
    axis = _unit(p[elbow].mean(0)-pivot)
    if pivot[0] >= 0. or axis[1] < .65:
        raise ValueError('Expected the hanging right hand')
    origin = pivot+13.*axis
    up = _unit(axis+[.13, 0., .08])
    across = _unit(np.cross(up, [0., 0., 1.]))
    front = np.cross(across, up)
    t = body['triangles']
    patch = p[t[(skin & (p[:, 0] < 0.))[t].all(1)]]-origin
    h = patch@up
    patch = patch[(h.min(1) < 7.) & (h.max(1) > -7.)]
    # Use actual skin, including oblique facets outside the nominal cut.
    # Keep the support local so a raised opposite hand cannot change it.
    patch = patch[(np.linalg.norm(patch, axis=2) < 90.).any(1)]
    phi = 2.*np.pi*np.arange(6*COUNT)/(6*COUNT)
    rays = np.cos(phi[:, None])*front+np.sin(phi[:, None])*across
    support = np.array([_hit(patch, ray, 5.35) for ray in rays])
    if not (32. < support.min() and support.max() < 75.):
        raise ValueError('Unexpected wrist section')
    path = rays*support[:, None]
    # Equal arc intervals around the oval. Check the actual chord across
    # each tight turn and keep a narrow opening between neighbouring beads.
    path = np.vstack((path, path[0]))
    length = np.r_[0., np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    steps = np.arange(COUNT)*length[-1]/COUNT
    centres = np.stack([np.interp(steps, length, v) for v in path.T], axis=1)
    radius = .5*np.linalg.norm(centres-np.roll(centres, 1, axis=0), axis=1).min()-.08
    if not 4.8 < radius < 5.5:
        raise ValueError('Unexpected bead pitch')
    # Project once more at the final bead size, removing the small chord
    # errors from the skin fit and allowing a hairline gap for quantisation.
    rays = _unit(centres)
    reach = np.array([_hit(patch, ray, radius+.17) for ray in rays])
    centres = rays*reach[:, None]+origin
    return centres, radius, up


def _faces(rows, sides, count=1):
    # Closed surfaces of revolution, including the walls of the drilled bore.
    i = np.arange(count*rows*sides, dtype='i4').reshape(count, rows, sides)
    j, k = np.roll(i, -1, 2), np.roll(i, -1, 1)
    return np.stack((i, j, k, k, j, np.roll(k, -1, 2)), axis=-1).reshape(-1, 3)


def _beads(centre, radius, axis, up):
    angle = np.arange(SIDES)*(2.*np.pi/SIDES)
    radial = up*np.cos(angle[:, None])+np.cross(axis, up)[:, None]*np.sin(angle[:, None])
    # Round both lips of each hole. The two end rings join through the
    # interior instead of capping the stone where the elastic must pass.
    start = np.arcsin(1.66/radius)
    theta = np.linspace(start, np.pi-start, 11)
    tip = radius*np.cos(start)
    u = np.r_[-tip+.23, -tip-.01, -radius*np.cos(theta), tip+.01, tip-.23]
    r = np.r_[1.30, 1.43, radius*np.sin(theta), 1.43, 1.30]
    frame = np.stack((u, r), axis=1)
    along = _unit(np.roll(frame, -1, 0)-frame)
    du, dr = _unit(along+np.roll(along, 1, 0)).T
    p = (centre[:, None, None]+u[:, None, None]*axis[:, None, None]
         +r[:, None, None]*radial[:, None])
    n = du[:, None, None]*radial[:, None]-dr[:, None, None]*axis[:, None, None]
    # A cool, nearly black polished stone. Small changes in the polish
    # break up the highlights. Darken the inner wall of each drilled hole.
    seed = np.arange(COUNT)[:, None, None]*2.39996
    rim = np.clip((r-1.30)/2.1, 0., 1.)[:, None]
    fleck = np.cos(3.*angle+seed+u[:, None]*2.3)
    shade = 1.+rim*(2.3+.73*np.sin(seed)+.46*fleck)
    rgba = np.empty(p.shape[:-1]+(4,))
    rgba[..., :3] = shade[..., None]*[.93, .98, 1.16]
    rgba[..., 3] = 55.+8.*np.cos(seed)+4.*fleck+40.*(1.-rim)
    return p, n, rgba, _faces(len(u), SIDES, COUNT)


def _elastic(centre, radius, axis, up):
    # Run straight through each bore. Bend the rubber between the two
    # seats inside adjacent holes so it stays clear of the bevels.
    path = (centre[:, None]+radius*np.array([-.75, .75])[:, None]*axis[:, None]).reshape(-1, 3)
    angle = np.arange(CORD_SIDES)*(2.*np.pi/CORD_SIDES)
    side = np.cross(axis, up).repeat(2, axis=0)
    n = up*np.cos(angle[:, None])+side[:, None]*np.sin(angle[:, None])
    p = path[:, None]+.67*n
    rgba = np.broadcast_to([5., 5., 6., 182.], p.shape[:-1]+(4,))
    return p, n, rgba, _faces(len(path), CORD_SIDES)


def build(body):
    centre, radius, up = _seat(body)
    axis = _unit(np.roll(centre, -1, 0)-np.roll(centre, 1, 0))
    beads = _beads(centre, radius, axis, up)
    cord = _elastic(centre, radius, axis, up)
    p, n, colors = [np.vstack((a.reshape(-1, width), b.reshape(-1, width)))
                    for a, b, width in zip(beads[:3], cord[:3], (3, 3, 4))]
    faces = np.vstack((beads[3], cord[3]+beads[0].size//3))
    # P35H v2 permits only the rigid bind joint on Teeth. The wrist is
    # already posed. U=0 selects the dielectric branch of M_Detail.
    joints = np.zeros((len(p), 4), dtype='u1')
    weights = np.zeros_like(joints)
    joints[:, 0], weights[:, 0] = 4, 255
    return dict(positions=(p*.001).astype('f4'), normals=n.astype('f4'),
                uv=np.zeros((len(p), 2), dtype='f4'), triangles=faces,
                colors=np.rint(colors).astype('u1'), joints=joints, weights=weights)
