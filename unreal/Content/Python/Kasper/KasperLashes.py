"""Comb the cine lash guides on the final Kasper blink pair (metres, Y up).

Use the original two segments per guide. Both targets use the
same skin attachment, length, curl and twist. Lid rotation changes the sweep.
"""
import numpy as np
from KasperGroom import _unit, build


def _anchors(head, lid, roots, upper):
    """Choose one skin triangle and barycentric point for both endpoints.

    The original skin attachment may roll behind the lid at closure. Sample
    outward-facing facets immediately beside the old margin in millimetres.
    Reject any linear path that enters the swept corneal bounding sphere.
    """
    poses = np.stack((head['positions'], lid['positions']), 1).astype(float)*1000.
    grid = np.array([(i, j, 8-i-j) for i in range(9) for j in range(9-i)])
    bary = (grid+.25)/8.75
    fit = np.zeros_like(roots)
    # Keep the root line irregular without collapsing adjacent stems into
    # the same crease at the canthi. Limit the jitter to a fraction of a mm.
    jitter = .18*np.sin(np.arange(len(roots))*17.515)
    eyes = head['eyes']
    for centre, front in zip(eyes['centers'], eyes['front_z'], strict=True):
        c = centre.astype(float)*1000.
        radius = front*1000.-c[2]
        x, y, z = (poses[:, 0]-c).T
        mask = (abs(x) < 16.) & (abs(y) < 8.) & (z > 4.)
        faces = head['triangles']
        faces = faces[mask[faces].all(1)]
        for phase in (0., .5, 1.):
            surface = (1.-phase)*poses[:, 0]+phase*poses[:, 1]
            a, b, d = surface[faces].transpose(1, 0, 2)
            faces = faces[_unit(np.cross(b-a, d-a))[:, 2] > .45]
        points = np.einsum('ijkl,mj->imkl', poses[faces], bary).reshape(-1, 2, 3)
        u = points[:, 0]-c
        v = points[:, 1]-points[:, 0]
        phase = np.clip(-(u*v).sum(1)/np.maximum((v*v).sum(1), 1.e-10), 0., 1.)
        safe = np.linalg.norm(u+phase[:, None]*v, axis=1) > radius+.16
        points = points[safe & (abs(points[:, 0, 0]) < 40.35)]
        order = np.argsort(points[:, 0, 0], kind='stable')
        along = points[order, 0, 0]
        taken = np.zeros(len(points), bool)
        for j in np.flatnonzero(c[0]*roots[:, 0, 0] > 0.):
            lo, hi = np.searchsorted(along, roots[j, 0, 0]+np.array([-3., 3.]))
            local = order[lo:hi]
            local = local[~taken[local]]
            if not len(local):
                raise ValueError('No available lash attachment')
            s = 1. if upper[j] else -1.
            delta = points[local]-roots[j]
            # Preserve spacing along the margin. Prefer the dry side of
            # each lid and tolerate more depth correction than lateral drift.
            cost = ((delta-[0., s*(.30+jitter[j]), 0.])**2*[4., 1., .24]).sum((1, 2))
            cost += 20.*np.maximum(0., -s*delta[:, 0, 1]-.18)
            best = local[cost.argmin()]
            # Reserve the surrounding patch, including adjacent triangles.
            x = points[best, 0, 0]
            left, right = np.searchsorted(along, [x-.075, x+.075])
            patch = order[left:right]
            distance = np.linalg.norm(points[patch, 0]-points[best, 0], axis=1)
            taken[patch[distance < .075]] = True
            fit[j] = points[best]
    return fit*.001


def pair(head, lid):
    if not np.array_equal(head['triangles'], lid['triangles']):
        raise ValueError('Inconsistent eyelid surfaces')
    opened, closed = (build(h, 'lash') for h in (head, lid))
    ids = opened['strand_ids']
    if not np.array_equal(ids, closed['strand_ids']):
        raise ValueError('Inconsistent lash guides')
    guide = head['hair']['lash']
    upper = guide['tint'][ids] > .6
    raw = np.stack([part['positions'].reshape(len(ids), 3, 2, 3)[:, 0].astype(float).mean(1)
                    for part in (opened, closed)], axis=1)
    roots = _anchors(head, lid, raw*1000., upper)
    x = roots[:, 0, 0]
    side = np.sign(x)
    # Variations follow guide IDs, independent of pose and export order.
    i = ids.astype('i8')
    roll = ((i*48271+2961) % 65521)/65521.
    angle = (((i*277803737+1013904223) ^ (i*48271)) & 65535)/65536.
    twist = ((i*2654435761) & 65535)/65536.
    feather = np.clip((abs(x)-.035)/.0045, 0., 1.)
    width = np.where(upper, .000080, .000053)*(.73+.51*roll)*(1.-.31*feather)
    length = guide['length'][ids]*np.where(upper, .86, .99)*(.80+.30*angle)*(1.-.21*feather)
    # Local clumps, shorter medial lashes and a fan towards each temple.
    lateral = np.clip((abs(x)-.014)/.025, 0., 1.)
    curl = np.where(upper, .22+.16*twist, -.13-.08*twist)
    group = np.sin(x*2470.+side*.57)
    spread = guide['direction'][ids, 0]*.39+side*lateral**2*.29+.085*group+.22*(roll-.5)
    lift = np.where(upper, .12+.20*angle, -.19-.33*angle)+.045*group
    t = np.array([0., .5, 1.])
    half = .5*width[:, None]*(1.-.82*t)
    rgb = opened['colors'].reshape(-1, 3, 2, 4)[:, :, 0, :3].astype(float)
    rgb *= (.67+.82*twist+1.4*feather)[:, None, None]
    color = np.empty((len(ids), 3, 4))
    color[:, :, :3] = rgb
    color[:, :, 3] = 146.+31.*roll[:, None]+9.*t
    color = np.rint(color).astype('u1').repeat(2, 1).reshape(-1, 4)

    def curve(shut):
        pitch = lift-shut*np.where(upper, .54-.08*lateral, .025)
        # A short, nearly straight take-off before the more curved tip.
        slope = pitch[:, None]+curl[:, None]*np.array([-.50, .50])
        axis = _unit(np.stack((np.broadcast_to(spread[:, None], slope.shape), slope,
                               np.ones_like(slope)), axis=-1))
        mid = np.zeros((len(ids), 3, 3))
        mid[:, 1:] = np.cumsum(axis, axis=1)*length[:, None, None]*.5
        return mid+roots[:, shut, None]

    def finish(layer, mid):
        axis = _unit(np.diff(mid, axis=1))
        tangent = np.stack((axis[:, 0], _unit(axis.sum(1)), axis[:, 1]), axis=1)
        # Match the winding of the existing upper and lower ribbons.
        across = np.column_stack((np.where(upper, 1., -1.), .64*(twist-.5), np.zeros_like(x)))
        normal = _unit(np.cross(across[:, None], tangent))
        offset = np.cross(tangent, normal)*half[:, :, None]
        pos = np.stack((mid-offset, mid+offset), axis=2)
        return dict(layer, positions=pos.reshape(-1, 3).astype('f4'),
                    normals=normal.repeat(2, 1).reshape(-1, 3).astype('f4'), colors=color.copy())

    return finish(opened, curve(0)), finish(closed, curve(1))
