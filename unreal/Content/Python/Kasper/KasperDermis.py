"""Secondary skin detail on the shared Kasper face/neck atlas, in P35H mm."""
import numpy as np

from KasperCloth import _smooth as ease


def _mask(x, y, z):
    # Stop clear of the orbital opening, tear ducts, nostrils and lip charts.
    side = abs(x)
    outer = ease(46., 60., side)
    eyes = np.maximum(outer, ease(1646., 1635., y))
    cheek = ease(31., 44., side)*eyes
    chin = ease(1581., 1570., y)
    return (np.maximum(cheek, chin)*ease(75., 101., z)*ease(1708., 1684., y)
            *ease(1494., 1526., y)*ease(137., 114., side))


def _noise(u, v, pitch, seed):
    # One address space for both charts. The chosen angles never wrap
    # around the nape, where the effect has already faded out.
    rng = np.random.default_rng(seed)
    cells = int(np.ceil(410./pitch))+4
    values = rng.uniform(-1., 1., (cells, cells)).astype('f4')
    a, b = (u+205.)/pitch, (v+205.)/pitch
    i, j = a.astype('i4'), b.astype('i4')
    s, t = ease(0., 1., a-i), ease(0., 1., b-j)
    low = values[j, i]+(values[j, i+1]-values[j, i])*s
    high = values[j+1, i]+(values[j+1, i+1]-values[j+1, i])*s
    return low+(high-low)*t


def _dots(u, v, pitch, footprint, seed):
    """Jittered follicles and small pigment islands. Prefilter before sampling."""
    rng = np.random.default_rng(seed)
    cells = int(np.ceil(410./pitch))+4
    a, b = (u+205.)/pitch, (v+205.)/pitch
    i, j = a.astype('i4'), b.astype('i4')

    def random():
        return rng.random((cells, cells), dtype='f4')[j, i]

    x, y = a-i-.2-.6*random(), b-j-.2-.6*random()
    radius = .075+.078*random()
    # Convolve the spots with a texel footprint, conserving integrated tint.
    square = radius**2
    sigma = square+(footprint/pitch)**2/12.
    # Fade the tails before reaching a cell boundary. Mottling the local
    # spacing in both axes removes rows on the shaved side of the cheek.
    edge = np.minimum(.5-abs(a-i-.5), .5-abs(b-j-.5))
    fade = ease(0., .14, edge)
    return fade*(random()**2)*square/sigma*np.exp(-.5*(x*x+1.19*y*y)/sigma)


def _spacing(xyz, rows, cols, i, j):
    a, b = xyz[rows-i, cols-j], xyz[rows+i, cols+j]
    step = .5*np.linalg.norm(a-b, axis=1)
    # Do not produce spikes where this texel touches the chart boundary.
    return np.where((a[:, 1] > 0.) & (b[:, 1] > 0.), np.maximum(.05, step), np.inf)


def apply(xyz, rgb, n, packed):
    """Update the current chart in place before normalisation and seam padding."""
    mask = _mask(*np.moveaxis(xyz, -1, 0))
    if mask[[0, -1]].any() or mask[:, [0, -1]].any():
        raise ValueError("Missing skin chart padding")
    rows, cols = np.nonzero(mask > 0.)
    if not len(rows):
        return
    # The UV rasterizer provides a six-pixel dead border.
    x, y, z = xyz[rows, cols].T
    gain = mask[rows, cols]
    dx = _spacing(xyz, rows, cols, 0, 1)
    dy = _spacing(xyz, rows, cols, 1, 0)
    pitch = np.minimum(1.6, np.sqrt(dx*dy))
    # Use a continuous arc around the jaw. Both halves share a field
    # without mirroring blemishes across the centre of the face.
    u, v = 104.*np.arctan2(x, z-42.), y-1600.
    blood = _noise(u, v, 12.7, 404)
    pigment = _noise(u, v, 4.6, 630)
    fine = _noise(u, v, 1.64, 72)
    pores = _dots(u+.29*fine, v+.43*pigment, 1.05, pitch, 352)
    spots = _dots(u+1.23*pigment, v+1.92*blood, 6.1, pitch, 490)
    # Slightly richer colour towards the outer cheeks. Separate the
    # warmer flecks from the less saturated shadow of a follicle.
    blush = np.exp(-((abs(x)-56.)/30.)**2-((y-1616.)/33.)**2)
    flush = 1.2*blood+.76*pigment+.44*fine+.83*blush
    tint = 3.7*blood+4.8*pigment+3.8*fine-29.*pores
    color = tint[:, None]*[.89, 1., .86]+flush[:, None]*[1.4, -3.5, -3.1]
    color -= spots[:, None]*[32., 50., 45.]
    rgb[rows, cols] += gain[:, None]*color
    packed[rows, cols, 0] += gain*(6.4*pigment+4.1*fine+12.*pores-3.*blush-5.*spots)
    # Physical height in mm. The jaw strip is much coarser horizontally
    # than the cheek chart. Scale each derivative independently.
    relief = np.zeros_like(mask)
    relief[rows, cols] = gain*(.014*pigment+.018*fine-.038*pores+.031*spots)
    for axis, sign, step in ((1, -1., dx), (0, 1., dy)):
        gradient = np.gradient(relief, axis=axis)[rows, cols]
        n[rows, cols, 1-axis] += sign*gain*np.clip(gradient/step, -.11, .11)
