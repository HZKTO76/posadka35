"""Asymmetric cotton folds and cover stitch for Kasper's standing red tee."""
import numpy as np

from KasperCloth import _shirt, _smooth as ease, chart_positions
from KasperHem import _openings
from KasperStance import _normals


def _pulls(x, y, z):
    """Fold axes and tension masks, in mm, shared by geometry and texture."""
    s = abs(x)
    # Draw from the two armholes to different points across the sternum.
    # Reduce the fall on the higher arm. Let the lower fold travel further.
    length = 242.-s
    upper = y-1363.-.038*x+length*(.28+.00033*x-.00055*length)
    lower = y-1325.-.025*x+length*(.48-.00047*x-.00084*length)
    chest = ease(138, 206, z)*ease(267, 211, s)*ease(1200, 1246, y)
    chest *= ease(1378, 1350, y)*ease(15, 145, s)
    # Short, steeper buckles running around the front of the upper arm.
    # Leave room for KasperHem's 18 mm allowance at each cuff.
    t = s-270.
    arm = y-1285.-.042*x-t*(.66-.00064*x-.0017*t)+.11*(z-116.)
    sleeve = ease(35, 89, z)*ease(227, 281, s)*ease(1378, 1350, y)
    sleeve *= ease(1260, 1291, y-.041*x)
    return upper, lower, arm, chest, sleeve


def _roll(d, w):
    return np.exp(-((d+w*.84)/w)**2)-.73*np.exp(-((d-w*.64)/(w*.86))**2)


def fit(body):
    """After KasperShirt, before collar and hems. Preserve the cut and UV seams."""
    p = body['positions']
    active = _shirt(body)
    x, y, z = p[active].astype('f8').T*1000.
    upper, lower, arm, chest, sleeve = _pulls(x, y, z)
    ripple = chest*(2.9*_roll(upper, 11.)+3.65*_roll(lower, 12.))
    # Keep the biceps covered even in the valley between buckles.
    crest = arm-34.+.13*(abs(x)-288.)
    bunch = sleeve*(1.04+2.54*np.exp(-((arm+8.)/10.)**2)
                    +1.42*_roll(crest, 12.))
    q = p.copy()
    q[active, 2] += .001*(ripple+bunch)
    return dict(body, positions=q, normals=_normals(body, q))


def _cover(points, edge):
    # Follow the physical edge across UV splits. Project to segments so the
    # thread spacing doesn't pulse with the sculpt's uneven vertex spacing.
    delta = np.roll(edge, -1, axis=0)-edge
    length = np.linalg.norm(delta, axis=1)
    arc = np.r_[0., np.cumsum(length)]
    # Use an integer number of stitch groups to close without a phase jump.
    freq = 2.*np.pi*(4*round(arc[-1]/20.8))/arc[-1]
    distance, phase = np.empty((2, len(points)), dtype='f4')
    for start in range(0, len(points), 512):
        tile = slice(start, start+512)
        offset = points[tile, None]-edge
        t = np.clip((offset*delta).sum(2)/length**2, 0., 1.)
        d2 = ((offset-t[:, :, None]*delta)**2).sum(2)
        i = np.argmin(d2, axis=1)
        row = np.arange(len(i))
        distance[tile] = np.sqrt(d2[row, i])
        phase[tile] = freq*(arc[i]+length[i]*t[row, i])
    # A double needle seam, with a shallow recess just above the stitching
    # where the doubled layer ends. The edge turn itself is real geometry.
    bead = np.exp(-((abs(distance-14.)-2.8)/1.55)**2)
    thread = bead*(.72+.28*np.cos(phase))
    crease = _roll(distance-18.8, 2.3)
    pucker = np.exp(-((distance-21.)/8.)**2)*np.sin(.25*phase+.12*distance)
    fade = ease(40., 30., distance)
    return fade*(.32*thread+.22*crease+.11*pucker), fade*(.22*thread+.062*crease+.032*pucker)


def finish(body, color, normal):
    """On the finished garment after KasperShirt.finish, before skin detail."""
    from PIL import Image
    if color.size != (2240, 1136) or normal.size != color.size:
        raise ValueError('Unexpected jersey atlas size')
    # The bindings use the original panel's texels. Only sample the cut
    # pieces here, so the two cuff loops remain those of the outer edge.
    tri = body['triangles']
    panels = tri[_shirt(body)[tri[:, 0]]][:85616]
    box = (418, 0, 1767, 583)
    xyz = chart_positions(body, panels, box)*1000.
    x, y, z = np.moveaxis(xyz, -1, 0)
    upper, lower, arm, chest, sleeve = _pulls(x, y, z)
    # Keep clear of the texels reused for the rolled collar and waistband.
    chest *= ease(1278, 1305, y)
    # Narrow creases split off from the broader rolls above the armhole.
    # Break them up as tension dissipates towards the centre of the chest.
    bend = 1.6*np.sin(.053*x+.02*z)
    gather = chest*(_roll(upper+5.+bend, 4.1)
                    +.58*_roll(lower-13.+.063*x, 3.6)*ease(208, 111, abs(x)))
    flare = arm+.18*(abs(x)-320.)+bend
    gather += sleeve*(_roll(flare+25., 4.8)+.66*_roll(flare+1., 3.5)
                      +.75*_roll(arm-50.+bend, 5.)*ease(318, 246, abs(x)))
    height, tint = .51*gather, .041*gather
    for ring in _openings(dict(body, triangles=panels)):
        if len(ring) == 288:
            continue
        edge = body['positions'][ring]*1000.
        near = ((xyz > edge.min(0)-42.) & (xyz < edge.max(0)+42.)).all(2)
        relief, dye = _cover(xyz[near], edge)
        height[near] += relief
        tint[near] += dye
    rgb, normals = np.array(color), np.array(normal)
    x0, y0, x1, y1 = box
    patch = rgb[y0:y1, x0:x1]
    # Keep the thread's hue on already bright flecks of red yarn.
    peak = patch.max(2).astype('f4')
    headroom = 255.-peak
    rise = np.maximum(0., tint)*peak
    tint *= np.where(tint > 0., headroom/np.maximum(.01, np.hypot(headroom, rise)), 1.)
    patch[:] = np.clip(np.rint(patch*(1.+tint[:, :, None])), 0, 255)
    # Measure the pitch after fitting. Never take a derivative between
    # disconnected charts or renormalize unrelated parts of the atlas.
    inner = (height != 0)
    dy, dx = np.gradient(height)
    for axis, slope in enumerate((dy, dx)):
        step = np.linalg.norm(np.gradient(xyz, axis=axis), axis=2)
        inner &= (step > .25) & (step < 5.)
        inner &= (np.roll(y, 1, axis) > 0) & (np.roll(y, -1, axis) > 0)
        slope[inner] /= step[inner]
    patch = normals[y0:y1, x0:x1]
    field = patch[inner]/127.5-1.
    field[:, 0] -= dx[inner]
    field[:, 1] += dy[inner]
    field /= np.linalg.norm(field, axis=1, keepdims=True)
    patch[inner] = np.rint(127.5*(field+1.))
    return Image.fromarray(rgb), Image.fromarray(normals)
