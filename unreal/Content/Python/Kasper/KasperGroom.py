"""Bake Kasper's own cine guides to tapered, camera-independent P35H ribbons.

Call build(KasperHead.decode(path), group) per section. Distances in metres,
Y up, Z forward. RGB is linear, A stores roughness, all four are bytes.
The root triangle IDs in the source index the subdivided, UV-split face.
"""
import numpy as np

# Short hair profile from the project's Kasper character. Width in mm,
# length multiplier, curl, gravity, variation, taper and segments per guide.
_PROFILE = {
    'scalp': (.085 * 5.4, 1., .30, .05, .10, .5, 3),
    'brow': (.048 * 1.85, .84, .05, .03, .06, .85, 2),
    'lash': (.024 * 1.85, .56, 0., -.26, .02, .85, 2),
    'beard': (.070 * 2.1, 1., .12, .06, .10, .6, 2),
}


def _unit(v):
    length = np.linalg.norm(v, axis=-1, keepdims=True)
    if not np.all(np.isfinite(length) & (length > 1.e-12)):
        raise ValueError('Invalid Kasper strand frame')
    return v / length


def _linear(code):
    x = np.frombuffer(bytes.fromhex(code[1:]), dtype='u1')/255.
    return np.where(x < .04045, x/12.92, ((x+.055)/1.055)**2.4)


def scalp_mask(head):
    """Coverage per head vertex. Count every guide, weld UV seams, blur twice."""
    source = head['source_vertex']
    triangles = head['triangles']
    q = source[triangles.reshape(-1, 6)[:, [0, 1, 2, 5]]]
    a, b, _, d = head['positions'][triangles.reshape(-1, 6)[:, [0, 1, 2, 5]]].transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(b-a, d-a), axis=1)*1.e6
    patch = np.bincount(q.ravel(), weights=area.repeat(4))
    linked = source[triangles[head['hair']['scalp']['triangle']]]
    hits = np.bincount(linked.ravel(), minlength=len(patch))
    strength = np.minimum(1., hits/np.maximum(.001, patch) * (27000*.55/len(linked)))
    degree = np.bincount(q.ravel())
    for _ in range(2):
        strength = np.bincount(q.ravel(), weights=strength[q].mean(1).repeat(4))/degree
    mask = np.clip((strength[source]-.03)/.16, 0., 1.)
    return (mask*mask*(3.-2.*mask)).astype('f4')


def _skin(head, tri, bary):
    # Apply a single blend of joints to every vertex of a strand. Round
    # only once, after combining the three corners, to keep the sum 255.
    table = np.zeros((len(tri), 25))
    contribution = bary[:, :, None]*head['weights'][tri]
    np.add.at(table, (np.arange(len(tri))[:, None, None], head['joints'][tri]), contribution)
    joints = np.argsort(-table, axis=1, kind='stable')[:, :4]
    value = np.take_along_axis(table, joints, axis=1)
    weights = np.rint(255.*value/value.sum(1, keepdims=True)).astype('i4')
    weights[:, 0] += 255-weights.sum(1)
    return joints.astype('u1'), weights.astype('u1')


def _lash_clearance(head, mid):
    # Some roots sit behind a second fold at full blink. Keep the roots
    # on their own triangles. Lay the free segment in front of the lid
    # surface along the +Z axis. Reject distant parts of the nose.
    points = head['positions'][head['triangles']].astype(float)
    root = mid[:, 0]
    low, high = points.min(1), points.max(1)
    use = ((high[:, 1] > 1.65) & (low[:, 1] < 1.67) & (high[:, 2] > .135)
           & ((high[:, 0] > .01) | (low[:, 0] < -.01)))
    points, low, high = points[use], low[use], high[use]
    extension = np.zeros(len(root))
    for start in range(0, len(root), 64):
        cuts = mid[start:start+64, 1:]
        a, b = cuts[:, 0], cuts[:, 1]
        samples = np.stack((a, (a+b)*.5, b), axis=1).reshape(-1, 3)
        x, y, z = samples.T[:, :, None]
        i, j = np.nonzero((x >= low[:, 0]) & (x <= high[:, 0]) &
                          (y >= low[:, 1]) & (y <= high[:, 1]) &
                          (z+.004 > low[:, 2]) & (z < high[:, 2]+.00013))
        p, q, r = points[j].transpose(1, 0, 2)
        u, v, d = (q-p).T, (r-p).T, (samples[i]-p).T
        det = u[0]*v[1]-u[1]*v[0]
        inv = 1./np.where(abs(det) > 1.e-15, det, 1.)
        k, l = (d[0]*v[1]-d[1]*v[0])*inv, (u[0]*d[1]-u[1]*d[0])*inv
        valid = (k >= 0) & (l >= 0) & (k+l <= 1.) & (abs(det) > 1.e-15)
        dz = k*u[2]+l*v[2]-d[2]
        np.maximum.at(extension, start+i[valid]//3, dz[valid]+.00013)
    return extension


def build(head, group, *, follow_skin=False, refine=False, profile=None, scalp_stride=5):
    """Return indexed mesh arrays. strand_ids maps each strip to its guide.

    refine=True combs the crown and softens the facial hair while retaining
    the authored root coordinates and source strand IDs.
    P35H v2 requires rigid head joint 4 for every hair and eyelash vertex.
    follow_skin=True blends the actual triangle weights for a free skinned
    preview, incompatible with the restricted rigid hair layer in P35H v2.
    """
    if group not in _PROFILE:
        raise ValueError('Unsupported Kasper hair group')
    width, scale, curl, gravity, variation, taper, steps = _PROFILE[group] if profile is None else profile
    guide = head['hair'][group]
    ids = np.flatnonzero(guide['length'] > 0)[::scalp_stride if group == 'scalp' else 1].astype('i4')
    tri = head['triangles'][guide['triangle'][ids]]
    bary = guide['barycentric'][ids].astype(float)
    bary /= bary.sum(1, keepdims=True)
    root = np.einsum('ij,ijk->ik', bary, head['positions'][tri])
    n = _unit(np.einsum('ij,ijk->ik', bary, head['normals'][tri]))
    direction = guide['direction'][ids].astype(float)
    length = guide['length'][ids, None].astype(float)*scale
    tint = guide['tint'][ids, None]
    if group == 'lash':
        length *= np.where(tint > .6, 1., .62)

    # Keep the authored sweep. Direct inward-pointing guides back above the
    # surface before applying curvature. Width and twist belong to the guide.
    x = abs(root[:, 0:1])
    y = root[:, 1:2]
    z = root[:, 2:3]
    floor = .26
    if group == 'scalp':
        # Short sideburns above the ears. Thin the ribbons as they shorten.
        ear = (np.clip((x-.059)/.009, 0., 1.)*np.clip((1.694-y)/.013, 0., 1.) *
               np.clip((z-.022)/.014, 0., 1.)*np.clip((.081-z)/.014, 0., 1.))
        length *= 1.-.87*ear
        width *= 1.-.80*ear
        floor += .36*ear
    elif group == 'beard':
        # The moustache grows out from the upper lip before it can fall.
        floor = .4+.8*np.clip((y-1.612)/.004, 0., 1.)*np.clip((.022-x)/.007, 0., 1.)
    elif group == 'lash':
        # Use the lid edge, not the crease normal. Mesh normals change sign
        # on the wet line, which otherwise turns lashes into the eyelid.
        n[:, 1] = np.where(tint[:, 0] > .6, -1., 1.)
        n[:, 2] = .22
        n[:, 0] *= .35
        n = _unit(n)
        direction[:, 1] *= .23
        direction[:, 2] = 1.
        direction[:, 0] *= .75
        gravity = np.where(tint > .6, -.10, -.26)
    strand_light = 1.
    if refine and group in ('scalp', 'beard'):
        # Independent fixed variation channels, stable along the entire strand.
        i = ids[:, None].astype('i8')
        roll = ((i*48271+2961) % 65521)/65521.
        phase = ((i*31469+947) % 32749)/32749.
        lateral = root[:, 0:1]
        if group == 'scalp':
            # Draw a soft part off centre. Lay the top along the local tangent
            # while keeping the existing taper around the ears and neck.
            crown = np.clip((y-1.695)/.037, 0., 1.)*np.clip((z+.008)/.042, 0., 1.)
            part = lateral+.031+.20*(z-.115)
            sweep = np.tanh(part/.009)
            lock = np.sin(129.*lateral+47.*z)
            comb = np.column_stack((sweep, -.32+.09*lock, .40+.24*lock))
            flow = direction*.37+comb*.63
            tangent = _unit(flow-n*(flow*n).sum(1, keepdims=True))
            smooth = _unit(tangent + n*(.12+.08*roll+.045*lock))
            direction = _unit(direction+(smooth-direction)*crown)
            length *= 1.-crown*(.15+.07*phase)
            width *= 1.-.15*crown
            floor -= .14*crown
            variation = .10-.071*crown
            curl = .30-.145*crown
            gravity = .05+.035*crown
            taper = .63
        else:
            # Reduce the solid band formed by densely packed underside roots.
            # Feather the moustache tips and the narrow bridge below the lip.
            upper = (y > 1.585) & ((x > .020) | (y > 1.597))
            corner = np.clip((x-.023)/.016, 0., 1.)
            centre = np.exp(-((lateral-.002)/.0032)**2)
            bridge = np.clip((y-1.559)/.016, 0., 1.)
            underside = np.clip((.145-z)/.026, 0., 1.)
            edge = np.clip((x-.009-.003*phase)/.022, 0., 1.)
            side = np.tanh(lateral/.007)
            # Fade the low, outer ends into stubble, without a hard cut line.
            lip_edge = np.clip((1.606-y+.004*(roll-.5))/.017, 0., 1.)*corner
            density = np.where(upper, (.71-.48*corner-.30*centre)*(1.-.74*lip_edge),
                               (.67-.39*bridge)*(.96-.80*edge)*(.95-.51*underside))
            width *= (.42+roll)*density
            length *= np.where(upper, (.74+.34*phase)*(.96-.42*corner)*(1.-.39*lip_edge),
                               (.72+.55*phase)*(1.-.60*edge)*(1.-.27*bridge))
            direction[:, :1] += np.where(upper, side*.15, -.28*side)+.20*(phase-.5)
            direction[:, 1:2] -= np.where(upper, -.15*corner, .24)
            direction[:, 2:3] += .70*underside
            # Let the roots on the concave transition grow clear of the fold.
            fold = np.clip((1.569-y)/.009, 0., 1.)*np.clip((x-.012)/.009, 0., 1.)
            bridge_root = np.clip((y-1.575)/.008, 0., 1.)*np.clip((.018-x)/.01, 0., 1.)
            floor += .55*fold+.25*bridge_root
            length *= 1.-.65*fold
            variation = .13+.12*roll
            taper = .70
            strand_light = .97+.55*phase+np.where(upper, .13+.22*corner, 0.)
    dot = (direction*n).sum(1, keepdims=True)
    direction = _unit(direction + n*np.maximum(0., floor-dot))
    seed = ((ids.astype('i8')*2654435761) & 65535)[:, None]/65536.
    angle = (seed-.5)*1.24
    side = _unit(np.cross(direction, n))
    side = side*np.cos(angle)+np.cross(direction, side)*np.sin(angle)
    width = width*(.865+.27*seed)
    t = np.linspace(0., 1., steps+1)
    along = length*t
    lift = along*curl*(1.-.9*t)
    jitter = along*variation*np.sin(t*2.6+seed*40.)*(2.*seed-1.)
    mid = (root[:, None]+direction[:, None]*along[:, :, None] +
           n[:, None]*lift[:, :, None]+side[:, None]*jitter[:, :, None])
    mid[:, :, 1] -= along*t*gravity
    if group == 'lash':
        # The outer canthus also overhangs the globe, where the skin ends.
        corner = np.clip((abs(root[:, 0])-.034)/.004, 0., 1.)
        clearance = np.maximum(.00052*corner, _lash_clearance(head, mid))
        mid[:, 1:, 2] += clearance[:, None]
    half = (.0005*width*(1.-taper*t))[:, :, None]*side[:, None]
    pos = np.stack((mid-half, mid+half), axis=2)
    norms = _unit(n[:, None]+.12*t[None, :, None]*direction[:, None] +
                  .82*((seed-.5)*side)[:, None])
    a, b = map(_linear, guide['colors'])
    rgb = (a+(b-a)*(.85*tint))[:, None]*(.58+.48*t[None, :, None])
    if refine and group == 'beard':
        rgb *= strand_light[:, None]
    rgba = np.empty((len(ids), steps+1, 4))
    rgba[:, :, :3] = rgb
    rgba[:, :, 3] = .70+.12*seed if group == 'scalp' else .74
    nverts = 2*(steps+1)
    uv = np.column_stack((np.tile([0., 1.], steps+1), t.repeat(2)))
    faces = (np.arange(len(ids))[:, None, None]*nverts +
             np.arange(steps)[None, :, None]*2+[0, 1, 2, 1, 3, 2])
    if follow_skin:
        joints, weights = _skin(head, tri, bary)
    else:
        joints = np.zeros((len(ids), 4), dtype='u1')
        weights = np.zeros_like(joints)
        joints[:, 0], weights[:, 0] = 4, 255
    return dict(positions=pos.reshape(-1, 3).astype('f4'),
                normals=norms.reshape(-1, 3).repeat(2, axis=0).astype('f4'),
                uv=np.tile(uv.astype('f4'), (len(ids), 1)),
                triangles=faces.reshape(-1, 3).astype('i4'),
                colors=np.rint(255.*rgba.reshape(-1, 4)).repeat(2, axis=0).astype('u1'),
                joints=joints.repeat(nverts, axis=0), weights=weights.repeat(nverts, axis=0),
                strand_ids=ids)



def lash_pair(neutral, closed):
    """Fit the two P35H poses over the envelope of an interpolated blink.

    Pass the result of KasperEyes.close_lids as closed. Keep the original
    neutral lash length. Move only the distal segment in the closed target.
    """
    if not np.array_equal(neutral['triangles'], closed['triangles']):
        raise ValueError('Mismatched Kasper face topology')
    first, last = build(neutral, 'lash'), build(closed, 'lash')
    if not np.array_equal(first['strand_ids'], last['strand_ids']):
        raise ValueError('Mismatched Kasper lash guides')
    p = first['positions'].reshape(-1, 3, 2, 3).astype(float).mean(2)
    q = last['positions'].reshape(-1, 3, 2, 3)
    end = q.astype(float).mean(2)
    delta = np.zeros(len(p))
    for t in np.arange(1, 8)/8.:
        mesh = (1.-t)*neutral['positions']+t*closed['positions']
        mask = _lash_clearance(dict(neutral, positions=mesh), (1.-t)*p+t*end)
        delta = np.maximum(delta, mask/t)
    q[:, 1:, :, 2] += delta[:, None, None]
    return first, last
