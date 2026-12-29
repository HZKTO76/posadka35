"""Restyle the two-segment beard guides in local head space. Dimensions in mm."""
import numpy as np
from KasperGroom import _unit


def _smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def fit(head, hair):
    """Retain the embedded guide roots, UV strips and rigid P35H skinning."""
    ids = hair['strand_ids']
    guide = head['hair']['beard']
    mesh = hair['positions'].reshape(len(ids), 3, 2, 3).astype('f8')*1000.
    base = mesh.mean(2)
    root = base[:, 0]
    prev = base[:, 1:]-root[:, None]
    ends = prev[:, 1]
    span = np.linalg.norm(ends, axis=1)
    x, y, z = root.T
    upper = (y > 1585.) & ((abs(x) > 20.) | (y > 1597.))
    # Stable independent channels, even when guide order changes.
    rng = np.random.default_rng(35375)
    growth, fly, twist, light, thickness = rng.uniform(-1., 1., (5, len(guide['length'])))[:, ids]
    # Coherent locks plus independent tips. Thicken the centre above the lip
    # while feathering a few longer outer tips along the corners.
    wave = np.sin(.63*x+.21*y+.035*z)
    side = np.tanh((x-.7)/3.1)
    middle = np.exp(-((x-.6)/6.)**2)
    edge = _smooth(20., 39., abs(x))
    tip = prev.copy()
    tip *= (1.13+.43*growth+.14*wave+.17*middle+.26*edge)[:, None, None]
    tip[:, 0, 0] += span*(.09*side+.135*twist+.12*wave-.30*middle*side)
    tip[:, 1, 0] += span*(.12*side+.28*twist+.13*wave-.68*middle*side+.15*edge*side)
    tip[:, 0, 1] += span*(.11*wave+.11*fly+.025*side-.075*middle)
    tip[:, 1, 1] += span*(.14*wave+.24*fly-.10+.045*side-.28*middle+.20*edge*growth)
    tip[:, :, 2] += span[:, None]*[.06, .135]
    # The chin pad folds back into the neck. Let the central locks project
    # out past that fold. Keep shorter, finer hairs in the shadowed return.
    chin = np.quantile(y[~upper], .1)
    chin_z = np.quantile(z[~upper & (y < chin+9.)], .7)
    high = _smooth(chin+6., chin+23., y)
    outside = _smooth(19., 38., abs(x-1.) + 2.1*twist)
    inside = _smooth(chin_z-1., chin_z-13., z)
    main = (1.-outside)*(1.-high)
    # Grow the lower beard in small locks. Neighbours share the fall,
    # hue and bend up to the last few mm, where individual tips splay.
    phase = x+.26*(y-chin)+.19*(z-chin_z)
    lock = np.floor(phase/2.65+.5)
    roll, curl, shade, fall = np.sin(np.outer([7.83, 3.57, 2.28, 4.62], lock)
                                      + np.array([1.9, 0., 4.1, 2.])[:, None])
    reach = (21.9+4.3*growth+3.75*fall+1.85*wave)*(1.-.14*inside)
    drop = reach*(1.-.22*outside)*np.maximum(.53, 1.-.00076*(x-1.)**2)
    front = reach*(.51+.22*inside+.12*fly)
    brush = .245*fly+.23*roll+.09*wave+.805*np.tanh((x-1.5)/13.)
    brush += (2.65*lock-phase)*.053
    end = np.column_stack((brush*drop, -drop, front))
    bend = np.column_stack((.084*twist+.19*curl+.035*side, .07*fly, .08+.09*wave))
    curve = np.stack((end*.51+bend*drop[:, None], end), axis=1)
    bridge = prev*(1.17+.30*growth-.65*outside)[:, None, None]
    bridge[:, :, 0] += span[:, None]*(.14*twist+.06*wave)[:, None]*[.34, 1.]
    bridge[:, :, 2] += span[:, None]*[.044, .1]
    chin_path = bridge+(curve-bridge)*main[:, None, None]
    # Keep lower cheek flyaways outside the folded skin. The embedded
    # triangle carries the actual local surface direction even at UV splits.
    a, b, c = head['positions'][head['triangles'][guide['triangle'][ids]]].astype('f8').transpose(1, 0, 2)
    normal = _unit(np.cross(b-a, c-a))
    local = np.linalg.norm(chin_path, axis=2)
    gap = local*.32-np.sum(chin_path*normal[:, None], axis=2)
    chin_path += normal[:, None]*np.maximum(0., gap)[:, :, None]
    chin_path[:, :, 2] += local*(.38*inside+.045)[:, None]
    # The fold curves sharply back at either side of the chin. Lift
    # the first bend along the front axis to clear the overhang.
    corner = _smooth(11., 23., abs(x))*inside
    chin_path[:, :, 2] += local*corner[:, None]*[.36, .12]
    path = np.where(upper[:, None, None], tip, chin_path)
    # Under the chin thousands of roots project to a few horizontal pixels.
    # A short downy fringe takes the place of wide ribbons along that fold.
    old_width = np.linalg.norm(mesh[:, 0, 1]-mesh[:, 0, 0], axis=1)
    lip = old_width*(.84+.21*middle-.26*edge+.12*wave)
    chin_width = (.047+.021*thickness+.007*wave)*(1.-.90*outside)*(1.-.65*inside)
    chin_width *= 1.-.47*_smooth(11., 23., abs(x))
    chin_width *= 1.40+.38*shade
    chin_width = chin_width*(1.-high)+old_width*.97*high
    width = np.maximum(.005, np.where(upper, lip, chin_width))
    # Place each strip across the brushed direction. Light with a mixture of
    # skin and outward-facing fibre normals to avoid a black underside.
    axis = _unit(path[:, 1])
    orig = hair['normals'].reshape(-1, 3, 2, 3).astype('f8')[:, 0, 0]
    facing = _unit(orig+[0., .24, .53])
    sideways = _unit(np.cross(axis, facing))
    across = _unit(sideways+.3*twist[:, None]*np.cross(axis, sideways))
    direction = _unit(np.stack((path[:, 0], path[:, 1]-path[:, 0]), axis=1))
    normal = _unit(np.cross(across[:, None], direction))
    normal = np.stack((normal[:, 0], normal.mean(1), normal[:, 1]), axis=1)
    n = _unit(facing[:, None]*.61+normal*.39)
    centre = np.concatenate((root[:, None], root[:, None]+path), axis=1)
    half = .5*width[:, None, None]*np.array([1., .68, .21])[None, :, None]*across[:, None]
    strips = np.stack((centre-half, centre+half), axis=2)
    color = hair['colors'].astype('f8').reshape(-1, 3, 2, 4)
    gain = 1.+.41*light+.33*inside*(~upper)
    gain *= 1.+main*(.43*shade-.17)*(~upper)
    color[:, :, :, :3] *= gain[:, None, None, None]*[1., 1.17, 1.32]
    color[:, :, :, 3] = (177.+14.*fly[:, None, None])
    return dict(hair, positions=(strips*.001).reshape(-1, 3).astype('f4'),
                normals=n.reshape(-1, 3).repeat(2, axis=0).astype('f4'),
                colors=np.rint(np.clip(color, 0., 255.)).reshape(-1, 4).astype('u1'))
