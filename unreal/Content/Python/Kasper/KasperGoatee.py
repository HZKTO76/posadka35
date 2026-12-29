"""Kasper's red portrait. Group the existing two-segment chin and lip guides in mm."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperGroom import _unit


def _faces(across, path):
    along = np.stack((path[:, 0], path[:, 1]-path[:, 0]), axis=1)
    return _unit(np.cross(across[:, None], along))


def fit(head, layer):
    """Comb KasperTuft output in the original jaw frame, before lip placement."""
    ids = layer['strand_ids']
    p = layer['positions'].astype(float).reshape(-1, 3, 2, 3)*1000.
    q = p.mean(2)
    root = q[:, 0]
    x, y, z = root.T
    path = q[:, 1:]-q[:, :1]
    tip = path[:, 1]
    length = np.linalg.norm(tip, axis=1)
    rng = np.random.default_rng(35612)
    fly, fuzz, glint = rng.uniform(-1., 1., (3, len(head['hair']['beard']['length'])))[:, ids]

    radius = abs(x-.6)
    side = np.tanh((x-.6)/3.)
    upper = (y > 1585.) & ((abs(x) > 20.) | (y > 1597.))
    chin = ease(1570., 1559., y)*ease(33., 20., radius)*ease(8., 20., length)
    bridge = (~upper)*ease(1559., 1572., y)*ease(17., 9., radius)*ease(3., 10., length)
    lip = upper*ease(44., 35., radius)*ease(3., 8., length)

    # Neighbouring roots form irregular bundles around the fold. The
    # midpoints bow away from the shared tips and curl in depth as well.
    phase = x+.17*(y-1556.)+.12*(z-155.)+.82*np.sin(.49*x)
    lock = np.rint(phase/3.9)
    curl = np.sin(4.16*lock+.6)
    wave = np.cos(2.54*lock-.5)
    drop = np.sin(1.84*lock-1.2)
    edge = ease(8., 24., radius)
    gather = 3.9*lock-phase
    sweep = .78*gather+2.65*curl+1.2*fly-.57*tip[:, 0]-.105*x*edge
    trim = 2.7*edge-2.9*drop+1.9*fuzz
    path[:, 0, 0] += chin*(.41*sweep-2.55*wave+.35*fly)
    tip[:, 0] += chin*sweep
    path[:, 0, 1] += chin*(.45*trim+.68*curl)
    tip[:, 1] += chin*trim
    path[:, 0, 2] += chin*(1.6*curl+.55*fly)
    tip[:, 2] += chin*(2.35*wave-.7*fuzz)

    # Separate the narrow vertical patch below the lip from the broad
    # chin fan, leaving the roots at the sides visible through the edges.
    shift = bridge*(-.58*tip[:, 0]-.14*x+.62*fly)
    path[:, 0, 0] += .44*shift
    tip[:, 0] += shift
    path[:, :, 1] -= (bridge*length)[:, None]*[.045, .12]
    path[:, :, 2] += (bridge*length)[:, None]*[.042, .06]

    # Part the moustache and brush the wings over the lip, turning down
    # towards the corners. Feather the outer strands into cheek stubble.
    turn = ease(17., 35., radius)
    direction = side*length*(.61-.42*turn+.064*fuzz)
    sweep = lip*.58*(direction-tip[:, 0])
    path[:, 0, 0] += .54*sweep+lip*length*.045*side
    tip[:, 0] += sweep
    path[:, 1, 1] -= lip*length*(.1*turn+.035*fly)
    path[:, :, 2] += (lip*length)[:, None]*[.045, .07]

    across = p[:, 0, 1]-p[:, 0, 0]
    normal = layer['normals'].astype(float).reshape(p.shape)
    # Tight turns in a ribbon can reverse its free segment around the
    # fixed transverse axis. Blend these guides back towards their old bend.
    face = _faces(across, path)
    outset = np.sum(face[:, 0]*normal[:, 0, 0], axis=1)
    hinge = np.sum(face[:, 0]*face[:, 1], axis=1)
    bend = ease(.56, .77, outset)*ease(.04, .38, hinge)
    path += (q[:, 1:]-q[:, :1]-path)*(1.-bend)[:, None, None]
    half = .5*(p[:, 1:, 1]-p[:, 1:, 0])
    fringe = ease(12., 26., abs(x+tip[:, 0]))
    gain = chin*(.08+.17*wave-.41*fringe)+bridge*.17+lip*(.12-.39*turn)
    half *= 1.+gain[:, None, None]
    p[:, 1:, 0], p[:, 1:, 1] = root[:, None]+path-half, root[:, None]+path+half
    face = _faces(across, path)
    targets = np.stack((face.mean(1), face[:, 1]), axis=1)
    weight = chin+bridge+lip
    amount = .72*weight[:, None, None, None]
    bent = _unit(normal[:, 1:]*(1.-amount)+amount*targets[:, :, None])
    normal[:, 1:] = np.where(amount > 0., bent, normal[:, 1:])
    rgba = layer['colors'].astype(float).reshape(-1, 3, 2, 4)
    shade = chin*(.23*wave+.16*curl+.07)-bridge*.12-lip*.065+weight*.11*glint
    rgba[:, 1:, :, :3] *= 1.+shade[:, None, None, None]
    return dict(layer, positions=(p*.001).reshape(-1, 3).astype('f4'),
                normals=normal.reshape(-1, 3).astype('f4'),
                colors=np.rint(rgba.clip(0., 255.)).reshape(-1, 4).astype('u1'))
