"""Style the authored P35H scalp ribbons after KasperGroom.build."""
import numpy as np
from KasperGroom import _unit
from KasperStance import _smooth


def fit(head, hair):
    ids = hair['strand_ids']
    g = head['hair']['scalp']
    tri = head['triangles'][g['triangle'][ids]]
    n = _unit(np.einsum('ij,ijk->ik', g['barycentric'][ids].astype(float),
                        head['normals'][tri]))
    strips = hair['positions'].astype(float).reshape(-1, 4, 2, 3)
    centre = strips.mean(2)
    root = centre[:, 0]
    segment = centre-root[:, None]
    x, y, z = root.T
    length = np.linalg.norm(segment[:, -1], axis=1)
    # Keep the original lay at the nape, ears and temples.
    crown = _smooth(1.692, 1.738, y)*_smooth(-.020, .046, z)
    frontal = _smooth(.084, .125, z)
    t = np.linspace(0., 1., 4)[None, :]
    # Persistent variation keyed to guide IDs.
    k = ids.astype('i8')
    salt = ((k*58217+101) % 43441)/43441.
    phase = ((k*30649+3361) % 65537)/65537.
    plume = ((k*18413+7191) % 51287)/51287.
    # Direction changes along clumps, crossing at the off-centre part.
    seam = x+.028+.18*(z-.110)+.0028*np.sin(103.*z)
    side = np.tanh(seam/.008)
    part = np.exp(-(seam/.008)**2)
    lock = 145.*x+218.*z+1.35*np.sin(69.*z+46.*x)
    wisp = .62*np.sin(lock)+.38*np.cos(271.*x-91.*z)
    wave = .70*np.cos(lock*.72+1.8)+.30*np.sin(102.*x+88.*z)
    stray = _smooth(.952, .995, plume)
    axis = _unit(segment[:, -1]-n*(n*segment[:, -1]).sum(1, keepdims=True))
    cross = np.cross(n, axis)
    bend = (.275*wisp+.11*wave+.08*(salt-.5)+.12*side*part+
            .17*frontal*(wisp+.5)+stray*(phase-.5)*.55)
    roll = (.13*wave+.09*(salt-.5)-.13*frontal*side)
    lateral = t*(roll[:, None]*(1.-t)+bend[:, None]*t)
    lift = (.052*wisp+.048*wave+.033*(phase-.5)+.125*stray-
            .06*part+.043*frontal)
    fall = _smooth(1.746, 1.773, y)
    radial = t*(lift[:, None]-.092*fall[:, None]*t)
    extension = t*(.05*wave+.09*(phase-.5)+.12*stray)[:, None]
    offset = ((length*crown)[:, None, None]*
              (cross[:, None]*lateral[:, :, None]+n[:, None]*radial[:, :, None]+
               axis[:, None]*extension[:, :, None]))
    gap = ((segment+offset)*n[:, None]).sum(2)
    lift_min = length[:, None]*t*.058
    offset += n[:, None]*np.maximum(0., lift_min-gap)[:, :, None]
    pos = strips+offset[:, :, None]
    # Temple edge, with free room for the glasses.
    mx = abs(x)
    edge = .0750-.032*(z-.080)
    outward = abs(centre[:, -1, 0])-mx
    trim_x = (edge-mx)/np.maximum(.0001, outward)
    slope = np.maximum(z-.075, 0.)
    drop = np.maximum(.0001, -segment[:, -1, 1])
    trim_y = (y-1.6773+.16*slope)/drop
    passing = (y-1.6728+.08*slope)/drop
    touch = ((y < 1.690) & (z > .068) & (z < .096) & (mx > .065) &
             (mx < .0751) & (passing > trim_x))
    trim = np.clip(np.maximum(trim_x, trim_y), .14, 1.)
    pos[touch] -= segment[touch, :, None]*(1.-trim[touch, None, None, None])
    # Thin flyaways and the lighter wisps near the part without moving roots.
    feather = (.32*stray+.15*part+.075*phase)*crown
    pos -= (strips-centre[:, :, None])*((feather[:, None]*t**2)[:, :, None, None])
    # Keep the soft scalp shading near the roots. Pick up part of the
    # ribbon bend for highlights along the newly separated locks.
    free = pos.mean(2)
    along = np.gradient(free, axis=1)
    span = pos[:, :, 1]-pos[:, :, 0]
    curve = _unit(np.cross(span, along))
    strength = (crown[:, None]*t)[:, :, None, None]
    normals = hair['normals'].astype(float).reshape(pos.shape)
    adjusted = _unit(normals+.28*strength*(curve[:, :, None]-normals))
    normals = np.where(strength > 0., adjusted, normals)
    # Colour and roughness are linear bytes in P35H. Modulate in clumps,
    # then vary strands within them. Never introduce glossy white streaks.
    rgba = hair['colors'].astype(float).reshape(-1, 4, 2, 4)
    tint = (.87+.105*wisp+.064*wave+.38*(salt-.5)+.18*stray-.09*part)
    tone = tint[:, None, None, None]*np.array([.955, 1., 1.055])
    rgba[:, :, :, :3] *= 1.+strength*(tone-1.)
    rgba[:, :, :, 3:] += strength*(.032*wave-.022*stray)[:, None, None, None]*255.
    return dict(hair, positions=pos.reshape(-1, 3).astype('f4'),
                normals=normals.reshape(-1, 3).astype('f4'),
                colors=np.rint(rgba).reshape(-1, 4).astype('u1'))
