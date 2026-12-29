"""Comb the second bend and feather the tips of Kasper's existing beard guides."""
import numpy as np

from KasperBeard import _smooth as ease
from KasperGroom import _unit


def fit(head, layer):
    """After KasperBeard.fit. Keep the complete pair of root vertices in place."""
    ids = layer['strand_ids']
    p = layer['positions'].astype(float).reshape(-1, 3, 2, 3)*1000.
    centres = p.mean(2)
    root = centres[:, 0]
    x, y, z = root.T
    path = centres[:, 1:]-root[:, None]
    span = np.linalg.norm(path[:, 1], axis=1)
    rng = np.random.default_rng(35188)
    fly, wave, roll, dry = rng.uniform(-1., 1., (4, len(head['hair']['beard']['length'])))[:, ids]
    side = np.tanh((x-.7)/4.)
    radius = abs(x-.7)
    # Offset the part slightly. Neighbours share a direction, while light
    # and curl vary across a lock. Work in millimetres in the posed head.
    phase = 1.16*x+.26*(y-1560.)+.28*(z-154.)
    curl = np.sin(phase)+.44*np.cos(phase*1.73+.6)
    lock = np.sin(.52*phase-.38)+.25*np.cos(phase*1.29)
    upper = (y > 1585.) & ((abs(x) > 20.) | (y > 1597.))
    lip = upper*ease(42., 29., radius)
    low = (~upper)*ease(1569., 1555., y)*ease(34., 20., radius)
    high = (~upper)*ease(1554., 1566., y)*ease(21., 12., radius)
    core = ease(24., 7., radius)
    centre = ease(10., 3., radius)
    # Moustache. Brush down from the philtrum, curl laterally at the
    # middle of the lip and taper down at the corners.
    reach = span*lip
    hook = ease(17., 30., radius)
    path[:, 0, 0] += reach*(.052*curl+.028*wave-.095*side*centre)
    path[:, 1, 0] += reach*(.087*curl+.066*wave-.155*side*centre-.15*hook*side)
    path[:, 0, 1] += reach*(.052*fly-.036-.043*hook)
    path[:, 1, 1] += reach*(.091*fly-.113-.16*hook+.058*lock)
    path[:, :, 2] += reach[:, None]*[.074, .115]

    # Vary the growth below the lip. Pinch the top, then open the patch
    # into the sides of the chin instead of continuing straight down.
    fan = ease(1586., 1571., y)
    shift = (.22*wave+.19*curl+(1.1*fan-.255)*side)*high
    path[:, 0, 0] += span*(.57*shift+.16*lock*high)
    path[:, 1, 0] += span*shift
    path[:, 0, 1] -= span*high*(.06+.10*fan+.076*fly)
    path[:, 1, 1] -= span*high*(.115+.224*fan+.13*fly+.082*lock)
    path[:, :, 2] += (span*high)[:, None]*[.14, .26]

    # Give the centre more fall and the sides shorter returns. The tips
    # separate into uneven groups, without moving their densely packed roots.
    fall = low*(.295*core+.092*lock+.114*fly-.055)
    sweep = low*(.131*curl+.067*wave-.09*core*side)
    path[:, 0, 0] += span*(.38*sweep+.054*low*lock)
    path[:, 1, 0] += span*sweep
    path[:, 0, 1] -= span*(.44*fall+.055*low*wave)
    path[:, 1, 1] -= span*fall
    path[:, :, 2] += (span*low)[:, None]*[.123, .068]

    # Root, middle and tip still have the same winding and UVs.
    width = np.linalg.norm(p[:, 0, 1]-p[:, 0, 0], axis=1)
    across = _unit(p[:, 0, 1]-p[:, 0, 0])
    gain = .075*lip+(.17*fan-.087)*high+low*(.103*core-.19)
    taper = np.column_stack((.68+gain, .21+.7*gain))
    half = (.5*width[:, None]*taper)[:, :, None]*across[:, None]
    p[:, 1:, 0] = root[:, None]+path-half
    p[:, 1:, 1] = root[:, None]+path+half
    direction = np.stack((path[:, 0], path[:, 1]-path[:, 0]), axis=1)
    n = _unit(np.cross(across[:, None], direction))
    n = np.stack((n[:, 0], n.mean(1), n[:, 1]), axis=1)
    old = layer['normals'].reshape(-1, 3, 2, 3)[:, :, 0]
    n = _unit(.49*old+.51*n)

    rgba = layer['colors'].astype(float).reshape(-1, 3, 2, 4)
    tint = 1.-.145*lip-.21*low-(.26*fan-.11)*high+.08*lock+.057*dry
    rgba[:, :, :, :3] *= tint[:, None, None, None]*np.array([.97, 1., 1.05])
    sigma = 171.+14.*dry+8.*lock+9.*high-6.*lip
    rgba[:, :, :, 3] = sigma[:, None, None]+np.array([-4., 1., 11.])[None, :, None]
    return dict(layer, positions=(p*.001).reshape(-1, 3).astype('f4'),
                normals=n.reshape(-1, 3).repeat(2, axis=0).astype('f4'),
                colors=np.clip(np.rint(rgba), 0, 255).reshape(-1, 4).astype('u1'))
